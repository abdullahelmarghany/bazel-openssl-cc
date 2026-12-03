#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>
#include <stdio.h>
#include <string.h>

#ifndef OPENSSL_NO_ASYNC
#error QNX-aligned core configuration must disable ASYNC
#endif

#if defined(EXPECT_NO_ASM) && !defined(OPENSSL_NO_ASM)
#error Portable mode must expose OPENSSL_NO_ASM to consumers
#endif

static int check_signature(const char *algorithm) {
    EVP_PKEY *key = NULL;
    EVP_PKEY_CTX *keygen = EVP_PKEY_CTX_new_from_name(NULL, algorithm, NULL);
    EVP_MD_CTX *sign = EVP_MD_CTX_new();
    EVP_MD_CTX *verify = EVP_MD_CTX_new();
    unsigned char signature[1024];
    size_t length = sizeof(signature);
    const unsigned char message[] = "local OpenSSL Linux/QNX evaluation";
    int result = 0;
    if (!keygen || !sign || !verify || EVP_PKEY_keygen_init(keygen) <= 0)
        goto out;
    if (strcmp(algorithm, "EC") == 0 &&
        EVP_PKEY_CTX_set_group_name(keygen, "prime256v1") <= 0)
        goto out;
    if (EVP_PKEY_generate(keygen, &key) <= 0 ||
        EVP_DigestSignInit(sign, NULL, EVP_sha256(), NULL, key) <= 0 ||
        EVP_DigestSign(sign, signature, &length, message, sizeof(message)) <=
            0 ||
        EVP_DigestVerifyInit(verify, NULL, EVP_sha256(), NULL, key) <= 0 ||
        EVP_DigestVerify(verify, signature, length, message, sizeof(message)) !=
            1)
        goto out;
    signature[length - 1] ^= 1;
    if (EVP_DigestVerify(verify, signature, length, message, sizeof(message)) ==
        1)
        goto out;
    result = 1;
out:
    EVP_MD_CTX_free(sign);
    EVP_MD_CTX_free(verify);
    EVP_PKEY_free(key);
    EVP_PKEY_CTX_free(keygen);
    return result;
}

int main(void) {
    static const unsigned char expected[] = {
        0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40,
        0xde, 0x5d, 0xae, 0x22, 0x23, 0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17,
        0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad,
    };
    unsigned char digest[EVP_MAX_MD_SIZE], random[32];
    unsigned int size = 0;
    SSL_CTX *tls = NULL;
    X509 *certificate = NULL, *decoded = NULL;
    X509_CRL *crl = NULL;
    EVP_PKEY *key = NULL;
    unsigned char *der = NULL;
    const unsigned char *cursor;
    int length, result = 1;

    printf("OpenSSL: %s\n", OpenSSL_version(OPENSSL_VERSION));
#ifdef __QNXNTO__
    if (strcmp(X509_get_default_cert_area(), "/usr/ssl") != 0)
#else
    if (strcmp(X509_get_default_cert_area(), "/etc/ssl") != 0)
#endif
    {
        fprintf(stderr, "Unexpected default certificate directory: %s\n",
                X509_get_default_cert_area());
        goto out;
    }
    if (OpenSSL_version_num() != OPENSSL_VERSION_NUMBER ||
        OPENSSL_VERSION_NUMBER != 0x30500090L)
        goto out;
    if (EVP_Digest("abc", 3, digest, &size, EVP_sha256(), NULL) != 1 ||
        size != sizeof(expected) || memcmp(digest, expected, size) != 0 ||
        RAND_bytes(random, sizeof(random)) != 1 || !check_signature("RSA") ||
        !check_signature("EC"))
        goto out;
    ERR_clear_error();
    tls = SSL_CTX_new(TLS_method());
    if (!tls || SSL_CTX_set_min_proto_version(tls, TLS1_2_VERSION) != 1)
        goto out;
    key = EVP_PKEY_Q_keygen(NULL, NULL, "EC", "prime256v1");
    certificate = X509_new();
    crl = X509_CRL_new();
    if (!key || !certificate || !crl || X509_set_version(certificate, 2) != 1 ||
        ASN1_INTEGER_set(X509_get_serialNumber(certificate), 1) != 1 ||
        !X509_gmtime_adj(X509_getm_notBefore(certificate), 0) ||
        !X509_gmtime_adj(X509_getm_notAfter(certificate), 3600) ||
        X509_NAME_add_entry_by_txt(
            X509_get_subject_name(certificate), "CN", MBSTRING_ASC,
            (const unsigned char *)"Evaluation only", -1, -1, 0) != 1 ||
        X509_set_issuer_name(certificate, X509_get_subject_name(certificate)) !=
            1 ||
        X509_set_pubkey(certificate, key) != 1 ||
        X509_sign(certificate, key, EVP_sha256()) <= 0 ||
        X509_verify(certificate, key) != 1)
        goto out;
    length = i2d_X509(certificate, &der);
    cursor = der;
    if (length <= 0 || !(decoded = d2i_X509(NULL, &cursor, length)) ||
        cursor != der + length || X509_verify(decoded, key) != 1)
        goto out;
    OPENSSL_free(der);
    der = NULL;
    if (X509_CRL_set_version(crl, 1) != 1 ||
        X509_CRL_set_issuer_name(crl, X509_get_subject_name(certificate)) !=
            1 ||
        X509_CRL_set1_lastUpdate(crl, X509_get0_notBefore(certificate)) != 1 ||
        X509_CRL_set1_nextUpdate(crl, X509_get0_notAfter(certificate)) != 1 ||
        X509_CRL_sign(crl, key, EVP_sha256()) <= 0 ||
        X509_CRL_verify(crl, key) != 1)
        goto out;
    length = i2d_X509_CRL(crl, &der);
    cursor = der;
    X509_CRL_free(crl);
    crl = NULL;
    if (length <= 0 || !(crl = d2i_X509_CRL(NULL, &cursor, length)) ||
        cursor != der + length || X509_CRL_verify(crl, key) != 1)
        goto out;
    printf(
        "PASS: matching 3.5.9 headers/runtime; no-async; SHA256; RNG; RSA/EC "
        "signatures\n");
    printf(
        "PASS: tampered signature rejection; TLS context; signed X509/CRL DER "
        "round trips\n");
    result = 0;
out:
    if (result) {
        fprintf(stderr, "FAIL: core smoke test\n");
        ERR_print_errors_fp(stderr);
    }
    OPENSSL_free(der);
    X509_CRL_free(crl);
    X509_free(decoded);
    X509_free(certificate);
    EVP_PKEY_free(key);
    SSL_CTX_free(tls);
    return result;
}
