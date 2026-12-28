#!/usr/bin/env python3
"""Copy game hook sources from the 0.9 tree to the 0.16 game app, renamed.

    python3 tools/rexglue016/port_game_source.py <path relative to gta4-recomp/src> ...

Each file goes to glue/gta4-recomp-016/src/hooks/<same path>. 0.9 SDK names
become rex09 names (`rex::` -> `rex09::`, `<rex/...>` -> `<rex09/...>`), the
same rename the renderer's copy got, so the hooks build against the port's
0.9 headers (settings, logging, renderer types) shared through
liberty-runtime09. The generated-code macros (PPCContext, REX_LOAD_U32,
__imp__sub_*) are not SDK names and stay. Guest memory is 0.16's (the rex09/runtime.h facade returns the
title's GuestAddressSpace), so `memory::PageAccess` stays a 0.16 name. A
0.9 header the hooks include and that is not already in the renderer's copy (src/gpu/gta4_native/compat09) is
copied, renamed, into glue/gta4-recomp-016/compat. Local quoted includes next
to a source are copied along. Existing destination files are never
overwritten, so hand edits made for 0.16 stay.
"""
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
OLD_SDK = os.path.join(ROOT, "glue", "rexglue-sdk-main")
OLD_SRC = os.path.join(OLD_SDK, "gta4-recomp", "src")
OLD_INC = os.path.join(OLD_SDK, "include")
RENDERER_COMPAT = os.path.join(ROOT, "glue", "rexglue-0.16", "src", "gpu", "gta4_native", "compat09")
GAME = os.path.join(ROOT, "glue", "gta4-recomp-016")
DST_SRC = os.path.join(GAME, "src", "hooks")
DST_COMPAT = os.path.join(GAME, "compat")


# 0.9 headers replaced by hand-written 0.16 facades in glue/gta4-recomp-016/compat.
FACADES = {"runtime.h", "system/kernel_state.h"}


# REXLOG_*, REXGPU_*, REXKRNL_*, ... and REXLOG_DEFINE_CATEGORY: the 0.9 macro
# families of rex09/logging/macros.h.
LOG_MACROS = re.compile(
    r"\b(REX(?:LOG|SYS|KRNL|GPU|FS|CPU|APU|CODEGEN)(?:_CAT)?(?:_NOISY)?_[A-Z_]+)\b")


def rename(text):
    text = text.replace("#include <rex/", "#include <rex09/").replace('#include "rex/', '#include "rex09/')
    text = re.sub(r"\bnamespace rex\b", "namespace rex09", text)
    text = re.sub(r"(?<![A-Za-z0-9_])rex::", "rex09::", text)
    # Guest memory is 0.16's (rex09/runtime.h): its page access type is 0.16's.
    text = text.replace("rex09::memory::PageAccess", "::rex::memory::PageAccess")
    # The guest pointer arithmetic is the recompiled code's, i.e. 0.16's.
    text = text.replace("rex09::memory::GuestPtr", "::rex::memory::GuestPtr")
    # 0.16 has these: the hook macros and the port's persistent LZX decoder.
    text = text.replace("<rex09/hook.h>", "<rex/ppc/hook.h>")
    text = text.replace("<rex09/system/lzx.h>", "<rex/filesystem/lzx_persistent.h>")
    text = text.replace("rex09::lzx::", "::rex::lzx::")
    # The facade's memory() is the title's 0.16 address space.
    text = text.replace("rex09::memory::Memory*", "::rex::kernel::GuestAddressSpace*")
    # The port's 0.9 log macros carry a REX09 prefix in the game, beside
    # 0.16's REXLOG_* (compat09/rex09/logging/macros_game.h).
    return LOG_MACROS.sub(lambda m: "REX09" + m.group(1)[3:], text)


def read(path):
    with open(path, errors="surrogateescape") as f:
        return f.read()


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", errors="surrogateescape") as f:
        f.write(text)


def with_logging_include(text):
    """A file using the REX09 log macros includes their header (0.9 files
    often had them only through another SDK header)."""
    if "REX09" in text and "rex09/logging.h" not in text and "rex09/logging/macros.h" not in text:
        first = re.search(r"^#\s*include .*$", text, re.M)
        if first:
            text = text[:first.end()] + "\n#include <rex09/logging.h>" + text[first.end():]
    return text


def copy_header_closure(text, seen):
    for header in re.findall(r'#\s*include\s*[<"]rex/([^>"]+)[>"]', text):
        if header in seen:
            continue
        seen.add(header)
        renderer_copy = os.path.join(RENDERER_COMPAT, "rex09", header)
        if os.path.exists(renderer_copy):
            # A renderer header with inline log calls gets a shadow copy here
            # with the REX09 macro names (the game's compat root comes first).
            shadow = os.path.join(DST_COMPAT, "rex09", header)
            original = read(renderer_copy)
            renamed = LOG_MACROS.sub(lambda m: "REX09" + m.group(1)[3:], original)
            core = header == "cvar.h" or header.startswith("logging/")
            if renamed != original and not core and not os.path.exists(shadow):
                write(shadow, with_logging_include(renamed))
                print("  +shadow", header)
            copy_header_closure(original.replace("<rex09/", "<rex/"), seen)
            continue
        if header in FACADES:
            continue
        dst = os.path.join(DST_COMPAT, "rex09", header)
        src = os.path.join(OLD_INC, "rex", header)
        if os.path.exists(dst) or not os.path.exists(src):
            if not os.path.exists(src) and not os.path.exists(dst):
                print("  missing 0.9 header", header)
            continue
        original = read(src)
        write(dst, with_logging_include(rename(original)))
        print("  +header", header)
        copy_header_closure(original, seen)


def copy_source(rel, seen):
    src = os.path.join(OLD_SRC, rel)
    dst = os.path.join(DST_SRC, rel)
    original = read(src)
    if os.path.exists(dst):
        print("kept", rel)
    else:
        write(dst, with_logging_include(rename(original)))
        print("copied", rel)
    copy_header_closure(original, seen)
    for local in re.findall(r'#\s*include\s*"([^"]+)"', original):
        if local.startswith("rex/"):
            continue
        # Next to the file, or from the game's source root (its include path).
        for p in (os.path.normpath(os.path.join(os.path.dirname(src), local)),
                  os.path.normpath(os.path.join(OLD_SRC, local))):
            if os.path.exists(p) and p.startswith(OLD_SRC):
                rel_local = os.path.relpath(p, OLD_SRC)
                if rel_local not in seen:
                    seen.add(rel_local)
                    copy_source(rel_local, seen)
                break


def main():
    seen = set()
    for rel in sys.argv[1:]:
        copy_source(rel, seen)


if __name__ == "__main__":
    main()
