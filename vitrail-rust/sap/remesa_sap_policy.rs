// SPDX-License-Identifier: GPL-2.0-only
#![no_std]

const EACCES: i32 = 13;
const ENOENT: i32 = 2;
const ERANGE: i32 = 34;
const LIMIT: u64 = 1 << 32;
const MAX_PAGES: u32 = 32_768;

// Negative Linux errno. Check before subtracting, including the 4 GiB edge.
#[no_mangle]
pub extern "C" fn remesa_sap_rust_reloc(
    base: u64, extent: u64, access: u32, required: u32,
    addr: u64, bytes: u64, align: u32,
) -> i32 {
    if !align.is_power_of_two() || !(4096..LIMIT).contains(&addr)
        || addr & u64::from(align - 1) != 0 || bytes == 0 || bytes > LIMIT - addr
        || !(4096..LIMIT).contains(&base) || extent == 0 || extent > LIMIT - base
    {
        return -ERANGE;
    }
    if addr < base || addr - base >= extent {
        return -ENOENT;
    }
    if bytes > extent - (addr - base) {
        return -ERANGE;
    }
    if access == required { 0 } else { -EACCES }
}

#[no_mangle]
pub extern "C" fn remesa_sap_rust_backing(
    shared: u32, holds: u32, mapped: u32, has_pages: u32,
    inserted: u32, total: u32, base: u64, extent: u64, page_size: u32,
) -> i32 {
    if shared != 0 || holds != 1 || mapped != 0 {
        return -EACCES;
    }
    if has_pages != 1 || inserted == 0 || total > MAX_PAGES
        || inserted > MAX_PAGES - total
        || remesa_sap_rust_reloc(base, extent, 1, 1, base, extent, page_size) != 0
    {
        return -ERANGE;
    }
    0
}

// Returns the duplicate index, 0 for none, or UINT_MAX for invalid input.
// Caller holds the mutex and owns a sorted initialized PFN array of length n.
// usize matches unsigned long on the supported x86 kernel ABIs.
#[no_mangle]
pub unsafe extern "C" fn remesa_sap_rust_dup(pfns: *const usize, n: u32) -> u32 {
    if pfns.is_null() || n == 0 || n > MAX_PAGES {
        return u32::MAX;
    }
    // SAFETY: caller guarantees readable, aligned and initialized storage
    // for n elements; the bound above ensures all pointer offsets fit.
    let mut prev = unsafe { pfns.read() };
    let mut at = 1;
    while at < n {
        let next = unsafe { pfns.add(at as usize).read() };
        if prev == next {
            return at;
        }
        if prev > next {
            return u32::MAX;
        }
        prev = next;
        at += 1;
    }
    0
}
