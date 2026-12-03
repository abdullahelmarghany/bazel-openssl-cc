"""Fetch and generate OpenSSL inside a checksum-pinned Linux userspace."""

load(
    "//:pins.bzl",
    "OPENSSL_SHA256",
    "OPENSSL_URL",
    "OPENSSL_VERSION",
    "PERL_INTEGRITY",
    "PERL_URL",
    "PROOT_SHA256",
    "PROOT_URL",
    "PYTHON_SHA256",
    "PYTHON_URL",
    "ROOTFS_SHA256",
    "ROOTFS_URL",
)

def _check_host(ctx):
    if ctx.os.name != "linux" or ctx.os.arch not in ["amd64", "x86_64"]:
        fail("OpenSSL generation requires a Linux x86-64 fetch host; target platforms are Linux x86-64 and QNX aarch64.")

def _tools_impl(ctx):
    _check_host(ctx)
    ctx.download_and_extract(ROOTFS_URL, output = "rootfs", sha256 = ROOTFS_SHA256)
    ctx.download_and_extract(
        PYTHON_URL,
        output = "rootfs/opt/python",
        stripPrefix = "python",
        sha256 = PYTHON_SHA256,
    )
    ctx.download_and_extract(
        PERL_URL,
        output = "rootfs/opt/perl",
        stripPrefix = "perl-5.44.0-x86_64-linux-musl-static",
        integrity = PERL_INTEGRITY,
    )
    ctx.download(PROOT_URL, output = "proot", executable = True, sha256 = PROOT_SHA256)
    ctx.file("BUILD.bazel", 'exports_files(["proot"])\n')

generation_tools = repository_rule(implementation = _tools_impl)

_RECIPE_FILES = [
    "generator/common.py",
    "generator/generate_constants.py",
    "generator/repository_generate.py",
    "generator/extract_srcs.pl",
    "generator/configdata.pm.in",
    "generator/buildinf.h.in",
    "generator/configure_probe.sh.tpl",
    "overlay/BUILD.bazel",
    "overlay/MODULE.bazel",
    "overlay/bazel/batch_dofile.pl",
    "pregen/BUILD.bazel",
]

def _openssl_impl(ctx):
    _check_host(ctx)
    ctx.download_and_extract(
        OPENSSL_URL,
        sha256 = OPENSSL_SHA256,
        stripPrefix = "openssl-" + OPENSSL_VERSION,
    )
    for label, path in zip(ctx.attr.recipe, _RECIPE_FILES):
        ctx.file("_recipe/" + path, ctx.read(label), executable = False)
    ctx.file("_recipe/inputs.json", json.encode({
        "openssl": OPENSSL_SHA256,
        "python": PYTHON_SHA256,
        "perl": PERL_INTEGRITY,
        "rootfs": ROOTFS_SHA256,
        "proot": PROOT_SHA256,
    }), executable = False)
    ctx.file("_home/.keep", "", executable = False)
    ctx.file("_tmp/.keep", "", executable = False)
    ctx.file("_launcher.pl", ctx.read(ctx.attr.launcher), executable = False)

    proot = ctx.path(ctx.attr.proot)
    ctx.report_progress("Generating Linux/QNX sources with pinned Python, Perl and Linux userspace")
    result = ctx.execute(
        [
            str(proot.dirname.get_child("rootfs/opt/perl/bin/perl")),
            "-T",
            "-f",
            str(ctx.path("_launcher.pl")),
            str(ctx.path("_tmp")),
            str(proot),
            "-r",
            str(proot.dirname.get_child("rootfs")),
            "-b",
            str(ctx.path(".")) + ":/workspace",
            "-b",
            "/dev/null:/dev/null",
            "-w",
            "/workspace",
            "/bin/busybox",
            "env",
            "-i",
            "PATH=/bin:/usr/bin:/opt/perl/bin",
            "HOME=/workspace/_home",
            "TMPDIR=/workspace/_tmp",
            "LC_ALL=C",
            "TZ=UTC",
            "PYTHONHASHSEED=0",
            "/opt/python/bin/python3",
            "-I",
            "/workspace/_recipe/generator/repository_generate.py",
        ],
        environment = {
            "PERL5OPT": "",
            "PERL5LIB": "",
            "LC_ALL": "C",
        },
        timeout = 600,
        quiet = True,
    )
    if result.return_code:
        fail("Pinned OpenSSL generation failed (no host-tool fallback):\n" + result.stdout + "\n" + result.stderr)
    ctx.file("generation.log", result.stdout + result.stderr, executable = False)

openssl_repository = repository_rule(
    implementation = _openssl_impl,
    attrs = {
        "launcher": attr.label(default = Label("//generator:launch.pl"), allow_single_file = True),
        "proot": attr.label(mandatory = True, allow_single_file = True),
        "recipe": attr.label_list(default = [
            Label("//generator:" + path[len("generator/"):]) if path.startswith("generator/") else Label("//:" + path)
            for path in _RECIPE_FILES
        ]),
    },
)
