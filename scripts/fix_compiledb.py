# ruff: noqa
# pyright: reportMissingImports=false, reportUndefinedVariable=false
import atexit
import json
import os
import shlex
from SCons.Script import COMMAND_LINE_TARGETS

Import("env")


def _extra_include_flags(framework_dir, libdeps_dir):
    flags = []

    # Include all built-in Arduino-ESP32 library src directories for clangd
    if framework_dir:
        libs_root = os.path.join(framework_dir, "libraries")
        if os.path.isdir(libs_root):
            for entry in sorted(os.listdir(libs_root)):
                src_dir = os.path.join(libs_root, entry, "src")
                if os.path.isdir(src_dir):
                    flags.append(f"-I{src_dir}")

    # Include all installed community libraries in .pio/libdeps/<env>
    if libdeps_dir and os.path.isdir(libdeps_dir):
        for entry in sorted(os.listdir(libdeps_dir)):
            lib_dir = os.path.join(libdeps_dir, entry)
            if not os.path.isdir(lib_dir):
                continue
            inc_dir = os.path.join(lib_dir, "include")
            src_dir = os.path.join(lib_dir, "src")
            if os.path.isdir(inc_dir):
                flags.append(f"-I{inc_dir}")
            if os.path.isdir(src_dir):
                flags.append(f"-I{src_dir}")
            elif not os.path.isdir(inc_dir):
                flags.append(f"-I{lib_dir}")

    return flags


def filter_compiledb(db_path, project_dir, src_dir, framework_dir, libdeps_dir):
    if not os.path.isfile(db_path):
        return

    with open(db_path, "r", encoding="utf-8") as f:
        entries = json.load(f)

    filtered = []
    for entry in entries:
        file_path = entry.get("file", "")
        abs_file = (
            file_path
            if os.path.isabs(file_path)
            else os.path.abspath(os.path.join(project_dir, file_path))
        )
        if abs_file.startswith(src_dir + os.sep):
            filtered.append(entry)

    if not filtered:
        return

    extra_flags = _extra_include_flags(framework_dir, libdeps_dir)
    for entry in filtered:
        cmd = entry.get("command", "")
        tokens = shlex.split(cmd)
        existing = set(tokens)
        new_flags = [flag for flag in extra_flags if flag not in existing]
        if new_flags:
            insert_at = max(len(tokens) - 1, 0)
            tokens = tokens[:insert_at] + new_flags + tokens[insert_at:]
            entry["command"] = shlex.join(tokens)

    with open(db_path, "w", encoding="utf-8") as f:
        json.dump(filtered, f, indent=4)


if "compiledb" in COMMAND_LINE_TARGETS:
    db_path = env.subst("$COMPILATIONDB_PATH")
    if os.path.isfile(db_path):
        os.remove(db_path)

    project_dir = os.path.abspath(env.subst("$PROJECT_DIR"))
    src_dir = os.path.abspath(env.subst("$PROJECT_SRC_DIR"))
    framework_dir = env.PioPlatform().get_package_dir("framework-arduinoespressif32")
    libdeps_dir = env.subst("$PROJECT_LIBDEPS_DIR/$PIOENV")

    atexit.register(
        filter_compiledb, db_path, project_dir, src_dir, framework_dir, libdeps_dir
    )
