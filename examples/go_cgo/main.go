package main

/*
#cgo CFLAGS: -I${SRCDIR}/../../include
#cgo LDFLAGS: -L${SRCDIR}/../../build -Wl,-rpath,${SRCDIR}/../../build -llove_c
#include <love/liblove.h>
#include <stdlib.h>
*/
import "C"
import (
	"fmt"
	"os"
	"unsafe"
)

func main() {
	var major, minor, rev C.int
	var codename *C.char
	C.love_get_version(&major, &minor, &rev, &codename)
	fmt.Printf("love_get_version: %d.%d.%d (%s)\n", int(major), int(minor), int(rev), C.GoString(codename))

	var conf C.love_Config
	conf.identity = C.CString("go_cgo")
	defer C.free(unsafe.Pointer(conf.identity))
	conf.title = C.CString("love-cpp Go cgo smoke")
	defer C.free(unsafe.Pointer(conf.title))
	conf.modules_mask = C.LOVE_MOD_MVP
	conf.window.width = 320
	conf.window.height = 240

	if C.love_init(&conf) == 0 {
		err := C.love_get_error()
		msg := "unknown error"
		if err != nil {
			msg = C.GoString(err)
		}
		fmt.Fprintf(os.Stderr, "love_init failed: %s\n", msg)
		os.Exit(1)
	}
	defer C.love_quit()
}
