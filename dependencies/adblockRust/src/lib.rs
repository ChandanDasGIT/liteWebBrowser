//! C interface over brave/adblock-rust. See include/adblock_rust.h.
//! Every entry point catches panics, so a bad filter or URL never unwinds into C++.

use adblock::lists::{FilterSet, ParseOptions};
use adblock::request::Request;
use adblock::resources::{PermissionMask, Resource};
use adblock::Engine;
use std::ffi::{c_char, c_int, CStr, CString};
use std::panic::{catch_unwind, AssertUnwindSafe};

pub struct AdblockRustEngine {
    engine: Engine,
}

fn text<'a>(pointer: *const c_char) -> &'a str {
    if pointer.is_null() {
        return "";
    }
    unsafe { CStr::from_ptr(pointer) }.to_str().unwrap_or("")
}

fn owned(value: String) -> *mut c_char {
    CString::new(value.replace('\0', "")).map(CString::into_raw).unwrap_or(std::ptr::null_mut())
}

// One rule per selector: a single invalid selector then only drops its own rule.
fn hide_css<'a>(selectors: impl IntoIterator<Item = &'a String>) -> String {
    let mut css = String::new();
    for selector in selectors {
        css.push_str(selector);
        css.push_str("{display:none!important}\n");
    }
    css
}

#[no_mangle]
pub extern "C" fn adblock_engine_new_lists(
    lists: *const *const c_char,
    lengths: *const usize,
    permissions: *const u8,
    count: usize,
    resources: *const c_char,
    resources_length: usize,
) -> *mut AdblockRustEngine {
    let result = catch_unwind(|| {
        let mut set = FilterSet::new(false);
        for i in 0..count {
            let (list, length, permission) = unsafe { (*lists.add(i), *lengths.add(i), *permissions.add(i)) };
            if list.is_null() {
                continue;
            }
            let bytes = unsafe { std::slice::from_raw_parts(list as *const u8, length) };
            let options = ParseOptions { permissions: PermissionMask::from_bits(permission), ..ParseOptions::default() };
            set.add_filter_list(String::from_utf8_lossy(bytes).into_owned(), options);
        }
        let mut engine = Engine::new_with_filter_set(set);
        if !resources.is_null() {
            let bytes = unsafe { std::slice::from_raw_parts(resources as *const u8, resources_length) };
            // A broken resource list leaves the engine without scriptlets, not without blocking.
            if let Ok(list) = serde_json::from_slice::<Vec<Resource>>(bytes) {
                engine.use_resources(list);
            }
        }
        Box::into_raw(Box::new(AdblockRustEngine { engine }))
    });
    result.unwrap_or(std::ptr::null_mut())
}

#[no_mangle]
pub extern "C" fn adblock_engine_free(engine: *mut AdblockRustEngine) {
    if !engine.is_null() {
        let _ = catch_unwind(AssertUnwindSafe(|| drop(unsafe { Box::from_raw(engine) })));
    }
}

#[no_mangle]
pub extern "C" fn adblock_should_block(
    engine: *const AdblockRustEngine,
    url: *const c_char,
    source_url: *const c_char,
    request_type: *const c_char,
) -> c_int {
    if engine.is_null() {
        return 0;
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        let engine = unsafe { &*engine };
        match Request::new(text(url), text(source_url), text(request_type), "get") {
            Ok(request) => engine.engine.check_network_request(&request).should_block() as c_int,
            Err(_) => 0,
        }
    }));
    result.unwrap_or(0)
}

#[no_mangle]
pub extern "C" fn adblock_cosmetic_css(engine: *const AdblockRustEngine, url: *const c_char) -> *mut c_char {
    if engine.is_null() {
        return owned(String::new());
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        let engine = unsafe { &*engine };
        hide_css(engine.engine.url_cosmetic_resources(text(url)).hide_selectors.iter())
    }));
    owned(result.unwrap_or_default())
}

#[no_mangle]
pub extern "C" fn adblock_generic_css(
    engine: *const AdblockRustEngine,
    url: *const c_char,
    classes: *const c_char,
    ids: *const c_char,
) -> *mut c_char {
    if engine.is_null() {
        return owned(String::new());
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        let engine = unsafe { &*engine };
        let resources = engine.engine.url_cosmetic_resources(text(url));
        if resources.generichide {
            return String::new();
        }
        let classes = text(classes).lines().filter(|line| !line.is_empty());
        let ids = text(ids).lines().filter(|line| !line.is_empty());
        let selectors = engine.engine.hidden_class_id_selectors(classes, ids, &resources.exceptions);
        hide_css(selectors.iter())
    }));
    owned(result.unwrap_or_default())
}

#[no_mangle]
pub extern "C" fn adblock_scriptlet_script(engine: *const AdblockRustEngine, url: *const c_char) -> *mut c_char {
    if engine.is_null() {
        return owned(String::new());
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        let engine = unsafe { &*engine };
        engine.engine.url_cosmetic_resources(text(url)).injected_script
    }));
    owned(result.unwrap_or_default())
}

#[no_mangle]
pub extern "C" fn adblock_string_free(text: *mut c_char) {
    if !text.is_null() {
        drop(unsafe { CString::from_raw(text) });
    }
}
