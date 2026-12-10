#!/usr/bin/env python3
"""Generate and verify C99 enum/string bindings from upstream LÖVE StringMaps."""

import argparse
import json
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OVERRIDES_PATH = ROOT / "tools" / "api_overrides.json"
OUT_HEADER = ROOT / "include" / "love" / "liblove_enums.h"
OUT_CPP = ROOT / "src" / "capi" / "capi_enums.cpp"

ENTRY_RE = re.compile(r'\{\s*"((?:[^"\\]|\\.)*)"\s*,\s*([^}]+?)\s*\}')


def strip_c_comments_and_strings(text: str) -> str:
    """Remove C/C++ comments and string literals for identifier scanning."""
    pattern = re.compile(
        r'//.*?$|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
        re.S | re.M,
    )
    return pattern.sub(" ", text)


def parse_entries(block: str) -> list[tuple[str, str]]:
    """Extract (string_key, cpp_enum_value) pairs from an initializer block."""
    entries = []
    for key, val in ENTRY_RE.findall(block):
        val = val.strip().rstrip(",").strip()
        entries.append((key, val))
    return entries


def extract_upstream_map(spec: dict) -> list[tuple[str, str]]:
    """Parse an upstream StringMap or std::map from its C++ source file."""
    src_path = ROOT / spec["source_file"]
    text = src_path.read_text(encoding="utf-8")
    parser = spec["parser"]
    name = spec["map_name"]

    if parser == "std_map":
        pat = re.compile(
            re.escape(name) + r"\s*=\s*\{(.*?)\};",
            re.S,
        )
        m = pat.search(text)
    elif parser == "stringmap_array":
        pat = re.compile(
            re.escape(name) + r"\[\]\s*=\s*\{(.*?)\};",
            re.S,
        )
        m = pat.search(text)
    elif parser == "stringmap_macro":
        pat = re.compile(
            r"STRINGMAP_(?:CLASS_)?BEGIN\([^)]*,\s*"
            + re.escape(name)
            + r"\)\s*\{(.*?)\}\s*STRINGMAP_(?:CLASS_)?END\([^)]*,\s*"
            + re.escape(name)
            + r"\)",
            re.S,
        )
        m = pat.search(text)
    else:
        raise ValueError(f"Unknown parser {parser!r} for {spec['c_name']}")

    if not m:
        raise RuntimeError(
            f"Could not find {name!r} ({parser}) in {spec['source_file']}"
        )

    entries = parse_entries(m.group(1))
    if not entries:
        raise RuntimeError(
            f"Parsed 0 entries for {name!r} in {spec['source_file']}"
        )
    return entries


def make_c_enumerator(spec: dict, str_key: str, cpp_val: str) -> str:
    """Compute the C enum constant name (LOVE_*) for an upstream entry."""
    prefix = spec["prefix"]
    if spec.get("name_from_string_key"):
        stem = str_key.upper()
    else:
        stem = cpp_val
        for p in spec["strip_cpp_prefixes"]:
            if stem.startswith(p):
                stem = stem[len(p):]
                break
    return f"{prefix}{stem}"


def make_cpp_enumerator(spec: dict, cpp_val: str) -> str:
    """Compute the fully-qualified love::* C++ enumerator expression."""
    scope = spec["cpp_scope"]
    # If cpp_val already has a class qualifier like "Graphics::DRAW_LINE",
    # strip the class part when cpp_scope already ends with it.
    if "::" in cpp_val:
        cls_prefix = cpp_val.split("::", 1)[0] + "::"
        if scope.endswith(cls_prefix):
            cpp_val = cpp_val[len(cls_prefix):]
    return f"{scope}{cpp_val}"


def build_enum_records(overrides: dict) -> list[dict]:
    """Parse and validate all enum definitions against upstream StringMaps."""
    records = []
    for spec in overrides["enums"]:
        entries = extract_upstream_map(spec)
        seen_keys = set()
        seen_c_names = set()
        seen_cpp_vals = set()
        items = []

        zero_name = spec["zero_name"]
        if zero_name is not None:
            seen_c_names.add(zero_name)

        for str_key, cpp_val in entries:
            if str_key in seen_keys:
                raise RuntimeError(
                    f"Duplicate string key {str_key!r} in {spec['c_name']}"
                )
            seen_keys.add(str_key)

            c_enum = make_c_enumerator(spec, str_key, cpp_val)
            cpp_enum = make_cpp_enumerator(spec, cpp_val)

            if c_enum in seen_c_names:
                raise RuntimeError(
                    f"Duplicate C enumerator {c_enum!r} in {spec['c_name']}"
                )
            if cpp_enum in seen_cpp_vals:
                raise RuntimeError(
                    f"Duplicate C++ enumerator {cpp_enum!r} in {spec['c_name']}"
                )
            seen_c_names.add(c_enum)
            seen_cpp_vals.add(cpp_enum)

            items.append({
                "str_key": str_key,
                "c_name": c_enum,
                "cpp_name": cpp_enum,
            })

        records.append({
            "spec": spec,
            "items": items,
        })
    return records


def format_params(
    params: list[list[str]], enum_types: set[str], is_str: bool = False
) -> str:
    """Format a C parameter list, converting enum params to const char * for _str."""
    parts = []
    for ptype, pname in params:
        if is_str and ptype in enum_types:
            parts.append(f"const char *{pname}")
        elif ptype.endswith("*"):
            parts.append(f"{ptype}{pname}")
        else:
            parts.append(f"{ptype} {pname}")
    return ", ".join(parts)


def generate_header(overrides: dict, records: list[dict]) -> str:
    """Generate include/love/liblove_enums.h."""
    lines = [
        "/* Auto-generated by tools/gen_api.py -- DO NOT EDIT MANUALLY. */",
        "#ifndef LOVE_LIBLOVE_ENUMS_H",
        "#define LOVE_LIBLOVE_ENUMS_H",
        "",
        "#include <stddef.h>",
        "#include <stdint.h>",
        '#include "liblove_config.h"',
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
        "struct love_Texture;",
        "struct love_Source;",
        "struct love_File;",
        "struct love_Vector2;",
        "",
        "/* Stability rule: new love_EventType values are appended before LOVE_EVENT_MAX_ENUM. */",
        "typedef enum love_EventType",
        "{",
    ]

    ev_types = overrides["event_types"]
    for i, ev in enumerate(ev_types):
        comma = "," if i + 1 < len(ev_types) else ""
        if i == 0:
            lines.append(f"\t{ev} = 0{comma}")
        else:
            lines.append(f"\t{ev}{comma}")
    lines.append("} love_EventType;")
    lines.append("")

    for rec in records:
        spec = rec["spec"]
        items = rec["items"]
        c_type = spec["c_name"]
        zero_name = spec["zero_name"]

        lines.append(f"typedef enum {c_type}")
        lines.append("{")
        enum_entries = []
        if zero_name is not None:
            enum_entries.append(f"{zero_name} = 0")
        for idx, item in enumerate(items):
            if zero_name is None and idx == 0:
                enum_entries.append(f"{item['c_name']} = 0")
            else:
                enum_entries.append(item["c_name"])
        for idx, entry in enumerate(enum_entries):
            comma = "," if idx + 1 < len(enum_entries) else ""
            lines.append(f"\t{entry}{comma}")
        lines.append(f"}} {c_type};")
        lines.append("")

    for rec in records:
        spec = rec["spec"]
        c_type = spec["c_name"]
        snake = spec["snake_name"]
        lines.append(f"LOVE_API {c_type} love_{snake}_from_string(const char *s);")
        lines.append(f"LOVE_API const char *love_{snake}_to_string({c_type} val);")
    lines.append("")

    enum_types = {rec["spec"]["c_name"] for rec in records}
    for fn in overrides["dual_functions"]:
        ret = fn["ret"]
        name = fn["name"]
        params = fn["params"]
        ret_sep = "" if ret.endswith("*") else " "
        enum_params = format_params(params, enum_types, is_str=False)
        str_params = format_params(params, enum_types, is_str=True)
        lines.append(f"LOVE_API {ret}{ret_sep}{name}_enum({enum_params});")
        lines.append(f"LOVE_API {ret}{ret_sep}{name}_str({str_params});")
    lines.append("")

    lines.append("#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L && !defined(__cplusplus)")
    for fn in overrides["dual_functions"]:
        name = fn["name"]
        pnames = [p[1] for p in fn["params"]]
        arglist = ", ".join(pnames)
        dispatch = fn["dispatch"]
        lines.append(f"#\tdefine {name}({arglist}) _Generic(({dispatch}), \\")
        lines.append(f"\t\tchar *:       {name}_str, \\")
        lines.append(f"\t\tconst char *: {name}_str, \\")
        lines.append(f"\t\tdefault:      {name}_enum \\")
        lines.append(f"\t)({arglist})")
    lines.append("#else")
    for fn in overrides["dual_functions"]:
        name = fn["name"]
        pnames = [p[1] for p in fn["params"]]
        arglist = ", ".join(pnames)
        lines.append(f"#\tdefine {name}({arglist}) {name}_enum({arglist})")
    lines.append("#endif")
    lines.append("")
    lines.append("#if defined(__cplusplus) && __cplusplus >= 201103L")
    lines.append("#\tdefine LOVE_ASSERT_ENUM_SIZE(type, id) \\")
    lines.append('\t\tstatic_assert(sizeof(type) == 4, #type " must be 4 bytes (compile without -fshort-enums)")')
    lines.append("#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L && !defined(__cplusplus)")
    lines.append("#\tdefine LOVE_ASSERT_ENUM_SIZE(type, id) \\")
    lines.append('\t\t_Static_assert(sizeof(type) == 4, #type " must be 4 bytes (compile without -fshort-enums)")')
    lines.append("#else")
    lines.append("#\tdefine LOVE_ASSERT_ENUM_SIZE(type, id) \\")
    lines.append("\t\ttypedef char love_enum_size_check_##id[sizeof(type) == 4 ? 1 : -1]")
    lines.append("#endif")
    lines.append("")
    lines.append("LOVE_ASSERT_ENUM_SIZE(love_EventType, love_EventType);")
    for rec in records:
        c_type = rec["spec"]["c_name"]
        lines.append(f"LOVE_ASSERT_ENUM_SIZE({c_type}, {c_type});")
    lines.append("")
    lines.append("#ifdef __cplusplus")
    lines.append("}")
    lines.append("#endif")
    lines.append("#endif /* LOVE_LIBLOVE_ENUMS_H */")
    lines.append("")
    return "\n".join(lines)


def generate_cpp(records: list[dict]) -> str:
    """Generate src/capi/capi_enums.cpp matching upstream LÖVE style."""
    headers = []
    for rec in records:
        h = rec["spec"]["cpp_header"]
        if h not in headers:
            headers.append(h)

    lines = [
        "/* Auto-generated by tools/gen_api.py -- DO NOT EDIT MANUALLY. */",
        '#include "love/liblove_enums.h"',
        "",
    ]
    for h in headers:
        lines.append(f'#include "{h}"')
    lines.append("")

    for rec in records:
        c_type = rec["spec"]["c_name"]
        lines.append(
            f'static_assert(sizeof({c_type}) == 4, "short enums unsupported: {c_type}");'
        )
    lines.append("")

    for rec in records:
        spec = rec["spec"]
        items = rec["items"]
        c_type = spec["c_name"]
        cpp_type = spec["cpp_type"]
        snake = spec["snake_name"]

        lines.append(f"static bool to_cpp_{snake}({c_type} in, {cpp_type} &out)")
        lines.append("{")
        lines.append("\tswitch (in)")
        lines.append("\t{")
        for item in items:
            lines.append(f"\tcase {item['c_name']}:")
            lines.append(f"\t\tout = {item['cpp_name']};")
            lines.append("\t\treturn true;")
        lines.append("\tdefault:")
        lines.append("\t\treturn false;")
        lines.append("\t}")
        lines.append("}")
        lines.append("")

        lines.append(f"static bool from_cpp_{snake}({cpp_type} in, {c_type} &out)")
        lines.append("{")
        lines.append("\tswitch (in)")
        lines.append("\t{")
        for item in items:
            lines.append(f"\tcase {item['cpp_name']}:")
            lines.append(f"\t\tout = {item['c_name']};")
            lines.append("\t\treturn true;")
        lines.append("\tdefault:")
        lines.append("\t\treturn false;")
        lines.append("\t}")
        lines.append("}")
        lines.append("")

    lines.append('extern "C" {')
    lines.append("")
    for rec in records:
        spec = rec["spec"]
        c_type = spec["c_name"]
        cpp_type = spec["cpp_type"]
        snake = spec["snake_name"]
        gc_scope = spec["cpp_get_constant_scope"]

        lines.append(f"LOVE_API {c_type} love_{snake}_from_string(const char *s)")
        lines.append("{")
        lines.append("\tif (!s)")
        lines.append(f"\t\treturn static_cast<{c_type}>(0);")
        lines.append(f"\t{cpp_type} cpp_val;")
        lines.append(f"\tif (!{gc_scope}getConstant(s, cpp_val))")
        lines.append(f"\t\treturn static_cast<{c_type}>(0);")
        lines.append(f"\t{c_type} out = static_cast<{c_type}>(0);")
        lines.append(f"\tif (!from_cpp_{snake}(cpp_val, out))")
        lines.append(f"\t\treturn static_cast<{c_type}>(0);")
        lines.append("\treturn out;")
        lines.append("}")
        lines.append("")

        lines.append(f"LOVE_API const char *love_{snake}_to_string({c_type} val)")
        lines.append("{")
        lines.append(f"\t{cpp_type} cpp_val;")
        lines.append(f"\tif (!to_cpp_{snake}(val, cpp_val))")
        lines.append("\t\treturn nullptr;")
        lines.append("\tconst char *str = nullptr;")
        lines.append(f"\tif (!{gc_scope}getConstant(cpp_val, str))")
        lines.append("\t\treturn nullptr;")
        lines.append("\treturn str;")
        lines.append("}")
        lines.append("")

    lines.append("}")
    lines.append("")
    return "\n".join(lines)


def verify_header_hygiene(header_text: str) -> None:
    """Ensure C99 header contains no bare `love` identifier token."""
    stripped = strip_c_comments_and_strings(header_text)
    if re.search(r"\blove\b", stripped):
        raise RuntimeError(
            "Bare `love` identifier token found in include/love/liblove_enums.h"
        )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check",
        action="store_true",
        help="Verify generated files on disk match generator output.",
    )
    parser.add_argument(
        "--verify-engine-maps",
        action="store_true",
        help="Verify all upstream StringMaps parse and map 1:1 without loss.",
    )
    args = parser.parse_args()

    overrides = json.loads(OVERRIDES_PATH.read_text(encoding="utf-8"))
    records = build_enum_records(overrides)

    header_text = generate_header(overrides, records)
    cpp_text = generate_cpp(records)
    verify_header_hygiene(header_text)

    if args.verify_engine_maps:
        total = sum(len(r["items"]) for r in records)
        print(
            f"Verified {len(records)} engine StringMaps ({total} total entries)."
        )

    if args.check:
        mismatches = []
        for path, expected in [(OUT_HEADER, header_text), (OUT_CPP, cpp_text)]:
            if not path.exists():
                mismatches.append(f"Missing generated file: {path.relative_to(ROOT)}")
                continue
            actual = path.read_text(encoding="utf-8")
            if actual != expected:
                mismatches.append(f"Out of date: {path.relative_to(ROOT)}")
        if mismatches:
            for msg in mismatches:
                print(f"ERROR: {msg}", file=sys.stderr)
            return 1
        print("OK: Generated enum/string files are up to date.")
        return 0

    OUT_HEADER.parent.mkdir(parents=True, exist_ok=True)
    OUT_CPP.parent.mkdir(parents=True, exist_ok=True)
    OUT_HEADER.write_text(header_text, encoding="utf-8")
    OUT_CPP.write_text(cpp_text, encoding="utf-8")
    print(f"Wrote {OUT_HEADER.relative_to(ROOT)} and {OUT_CPP.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
