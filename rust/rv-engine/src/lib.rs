use std::ffi::CString;
use std::os::raw::c_char;

const ABI_VERSION: u32 = 1;

/// Returns the RV Engine C ABI version.
#[no_mangle]
pub extern "C" fn rv_engine_abi_version() -> u32 {
    ABI_VERSION
}

/// Returns a static status message. The caller must not free this pointer.
#[no_mangle]
pub extern "C" fn rv_engine_status() -> *const c_char {
    // A process-lifetime CString avoids returning a pointer to a temporary.
    static STATUS: std::sync::OnceLock<CString> = std::sync::OnceLock::new();
    STATUS
        .get_or_init(|| CString::new("RV Engine component loaded").expect("static string"))
        .as_ptr()
}

/// Returns 1 when compiled for 64-bit, otherwise 0.
#[no_mangle]
pub extern "C" fn rv_engine_is_64_bit() -> u32 {
    if cfg!(target_pointer_width = "64") { 1 } else { 0 }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn abi_version_is_one() {
        assert_eq!(rv_engine_abi_version(), 1);
    }

    #[test]
    fn reports_64_bit_for_x64_builds() {
        #[cfg(target_pointer_width = "64")]
        assert_eq!(rv_engine_is_64_bit(), 1);
    }

    #[test]
    fn status_is_not_null() {
        assert!(!rv_engine_status().is_null());
    }
}
