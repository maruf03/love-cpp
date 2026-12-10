use std::env;
use std::path::{Path, PathBuf};

fn has_love_c_lib(dir: &Path) -> bool {
    let candidates = [
        "liblove_c.so",
        "liblove_c.dylib",
        "liblove_c.a",
        "love_c.dll",
        "love_c.lib",
    ];
    candidates.iter().any(|name| dir.join(name).exists())
}

fn find_build_dir(manifest_dir: &Path) -> PathBuf {
    if let Ok(val) = env::var("LOVE_C_BUILD_DIR") {
        let p = PathBuf::from(&val);
        let resolved = if p.is_absolute() {
            p
        } else {
            manifest_dir.join(p)
        };
        if resolved.exists() {
            return resolved;
        }
        panic!(
            "LOVE_C_BUILD_DIR is set to '{}' (resolved: '{}'), but that directory does not exist",
            val,
            resolved.display()
        );
    }

    let repo_root = manifest_dir
        .parent()
        .and_then(|p| p.parent())
        .expect("examples/rust_ffi must be nested two levels below repo root");

    let base_candidates = ["build", "build-asan", "build-release", "build-debug"];
    let mut search_dirs = Vec::new();
    for base in &base_candidates {
        let dir = repo_root.join(base);
        search_dirs.push(dir.join("Release"));
        search_dirs.push(dir.join("Debug"));
        search_dirs.push(dir);
    }

    for dir in &search_dirs {
        if has_love_c_lib(dir) {
            return dir.clone();
        }
    }

    let default_build = repo_root.join("build");
    if default_build.exists() {
        return default_build;
    }

    panic!(
        "Could not locate liblove_c build directory. Build love_c first (e.g. `cmake -B build -G Ninja && ninja -C build love_c`) or set LOVE_C_BUILD_DIR."
    );
}

fn main() {
    println!("cargo:rerun-if-env-changed=LOVE_C_BUILD_DIR");
    println!("cargo:rerun-if-changed=build.rs");

    let manifest_dir = PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap());
    let build_dir = find_build_dir(&manifest_dir);
    let build_dir = build_dir.canonicalize().unwrap_or(build_dir);

    println!("cargo:rustc-link-search=native={}", build_dir.display());
    println!("cargo:rustc-link-lib=love_c");

    if cfg!(target_family = "unix") {
        println!("cargo:rustc-link-arg=-Wl,-rpath,{}", build_dir.display());
    }
}
