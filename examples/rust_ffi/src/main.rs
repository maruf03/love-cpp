use std::ffi::{CStr, CString};
use std::mem::size_of;
use std::os::raw::{c_char, c_int};
use std::ptr;

const LOVE_MOD_MVP: u32 = (1u32 << 18) - 1 - (1u32 << 10) - (1u32 << 13);

#[repr(C)]
#[derive(Copy, Clone, Debug, Eq, PartialEq)]
#[allow(dead_code)]
enum LoveEventType {
    None = 0,
    Quit = 1,
    KeyPressed = 2,
}

#[repr(C)]
#[derive(Copy, Clone, Debug, Eq, PartialEq)]
#[allow(dead_code)]
enum LoveKey {
    Unknown = 0,
    Return = 1,
    Escape = 2,
}

#[repr(C)]
#[derive(Copy, Clone, Debug, Eq, PartialEq)]
#[allow(dead_code)]
enum LoveVsyncMode {
    Adaptive = -1,
    Default = 0,
    Off = 1,
    On = 2,
}

#[repr(C)]
#[derive(Copy, Clone, Debug, Eq, PartialEq)]
#[allow(dead_code)]
enum LoveAlignMode {
    Left = 0,
    Center = 1,
    Right = 2,
    Justify = 3,
}

#[repr(C)]
struct LoveWindowSettings {
    width: i32,
    height: i32,
    x: i32,
    y: i32,
    minwidth: i32,
    minheight: i32,
    displayindex: i32,
    vsync_mode: i32,
    msaa: i32,
    refreshrate: f64,
    fullscreentype: i32,
    fullscreen: u8,
    resizable: u8,
    borderless: u8,
    disable_centered: u8,
    disable_dpiscale: u8,
    disable_stencil: u8,
    depth: u8,
    useposition: u8,
}

impl Default for LoveWindowSettings {
    fn default() -> Self {
        Self {
            width: 0,
            height: 0,
            x: 0,
            y: 0,
            minwidth: 0,
            minheight: 0,
            displayindex: 0,
            vsync_mode: 0,
            msaa: 0,
            refreshrate: 0.0,
            fullscreentype: 0,
            fullscreen: 0,
            resizable: 0,
            borderless: 0,
            disable_centered: 0,
            disable_dpiscale: 0,
            disable_stencil: 0,
            depth: 0,
            useposition: 0,
        }
    }
}

#[repr(C)]
struct LoveConfig {
    argv0: *const c_char,
    identity: *const c_char,
    source_path: *const c_char,
    title: *const c_char,
    icon_path: *const c_char,
    modules_mask: u32,
    renderers: [i32; 4],
    append_identity: u8,
    fused: u8,
    external_storage: u8,
    gamma_correct: u8,
    low_power_gpu: u8,
    trackpad_touch: u8,
    disable_audio_mix_with_system: u8,
    audio_mic: u8,
    window: LoveWindowSettings,
}

impl Default for LoveConfig {
    fn default() -> Self {
        Self {
            argv0: ptr::null(),
            identity: ptr::null(),
            source_path: ptr::null(),
            title: ptr::null(),
            icon_path: ptr::null(),
            modules_mask: 0,
            renderers: [0; 4],
            append_identity: 0,
            fused: 0,
            external_storage: 0,
            gamma_correct: 0,
            low_power_gpu: 0,
            trackpad_touch: 0,
            disable_audio_mix_with_system: 0,
            audio_mic: 0,
            window: LoveWindowSettings::default(),
        }
    }
}

extern "C" {
    fn love_get_version(
        major: *mut c_int,
        minor: *mut c_int,
        revision: *mut c_int,
        codename: *mut *const c_char,
    );
    fn love_init(conf: *const LoveConfig) -> u8;
    fn love_quit();
    fn love_get_error() -> *const c_char;
    fn love_event_pump();
    fn love_graphics_is_active() -> u8;
    fn love_graphics_clear();
    fn love_graphics_clear_rgba(r: f32, g: f32, b: f32, a: f32);
    fn love_graphics_present();
}

fn main() {
    // Verify C ABI enum layout (4-byte int, matching -fno-short-enums).
    assert_eq!(size_of::<LoveEventType>(), 4, "love_EventType must be 4 bytes");
    assert_eq!(size_of::<LoveKey>(), 4, "love_Key must be 4 bytes");
    assert_eq!(size_of::<LoveVsyncMode>(), 4, "love_VsyncMode must be 4 bytes");
    assert_eq!(size_of::<LoveAlignMode>(), 4, "love_AlignMode must be 4 bytes");

    let mut major: c_int = 0;
    let mut minor: c_int = 0;
    let mut revision: c_int = 0;
    let mut codename_ptr: *const c_char = ptr::null();

    unsafe {
        love_get_version(&mut major, &mut minor, &mut revision, &mut codename_ptr);
    }

    let codename = if codename_ptr.is_null() {
        "<null>"
    } else {
        unsafe { CStr::from_ptr(codename_ptr) }
            .to_str()
            .unwrap_or("<invalid-utf8>")
    };
    println!("liblove_c version: {major}.{minor}.{revision} ({codename})");
    assert!(major >= 12, "unexpected major version: {major}");

    let argv0 = CString::new("rust_ffi").unwrap();
    let identity = CString::new("rust_ffi_smoke").unwrap();
    let title = CString::new("love-cpp Rust FFI Smoke").unwrap();

    let conf = LoveConfig {
        argv0: argv0.as_ptr(),
        identity: identity.as_ptr(),
        title: title.as_ptr(),
        modules_mask: LOVE_MOD_MVP,
        window: LoveWindowSettings {
            width: 320,
            height: 240,
            vsync_mode: LoveVsyncMode::On as i32,
            ..Default::default()
        },
        ..Default::default()
    };

    let ok = unsafe { love_init(&conf) };
    if ok == 0 {
        let err_ptr = unsafe { love_get_error() };
        let err = if err_ptr.is_null() {
            "unknown error".to_string()
        } else {
            unsafe { CStr::from_ptr(err_ptr) }
                .to_string_lossy()
                .into_owned()
        };
        eprintln!("love_init failed: {err}");
        std::process::exit(1);
    }

    unsafe {
        love_event_pump();
        if love_graphics_is_active() != 0 {
            love_graphics_clear();
            love_graphics_clear_rgba(0.1, 0.2, 0.3, 1.0);
            love_graphics_present();
        }
        love_quit();
    }

    println!("rust_ffi smoke test passed");
}
