"""Bzlmod entry points; generated files live only in Bazel external repositories."""

load("//:repositories.bzl", "generation_tools", "openssl_repository")

def _impl(ctx):
    generation_tools(name = "openssl_generation_tools")
    names = {}
    for mod in ctx.modules:
        for tag in mod.tags.source:
            if tag.name in names:
                fail("Duplicate OpenSSL repository name: " + tag.name)
            names[tag.name] = True
            openssl_repository(
                name = tag.name,
                proot = "@openssl_generation_tools//:proot",
            )
    return ctx.extension_metadata(reproducible = True)

openssl = module_extension(
    implementation = _impl,
    tag_classes = {"source": tag_class(attrs = {"name": attr.string(mandatory = True)})},
)

def _repro_impl(ctx):
    generation_tools(name = "openssl_repro_tools")
    openssl_repository(name = "openssl_repro", proot = "@openssl_repro_tools//:proot")
    return ctx.extension_metadata(reproducible = True)

repro = module_extension(implementation = _repro_impl)
