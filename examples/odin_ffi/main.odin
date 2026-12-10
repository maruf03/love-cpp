package main

import "core:c"
import "core:fmt"
import "core:os"

foreign import love "system:love_c"

@(default_calling_convention = "c")
foreign love {
	love_get_version :: proc(major: ^c.int, minor: ^c.int, revision: ^c.int, codename: ^cstring) ---
	love_init :: proc(conf: rawptr) -> u8 ---
	love_quit :: proc() ---
	love_get_error :: proc() -> cstring ---
}

main :: proc() {
	major, minor, rev: c.int
	codename: cstring
	love_get_version(&major, &minor, &rev, &codename)
	fmt.printf("love_get_version: %d.%d.%d (%s)\n", major, minor, rev, codename)

	if love_init(nil) == 0 {
		err := love_get_error()
		fmt.eprintf("love_init failed: %s\n", err)
		os.exit(1)
	}
	defer love_quit()
}
