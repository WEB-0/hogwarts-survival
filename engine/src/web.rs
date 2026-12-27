// All interop data is owned here. World and Guide are repr(C), just like Mac.
use super::*;
#[unsafe(no_mangle)]
pub extern "C" fn new_world() -> *mut World {
  Box::into_raw(Box::new(unsafe {std::mem::zeroed::<World>()}))
}
#[unsafe(no_mangle)]
pub extern "C" fn allocate_words(count:usize)->*mut u32 {
  Box::into_raw(vec![0u32;count].into_boxed_slice()).cast()
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn free_words(pointer:*mut u32,count:usize) {
  drop(unsafe{Box::from_raw(std::ptr::slice_from_raw_parts_mut(pointer,count))});
}
