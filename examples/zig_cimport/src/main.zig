const std = @import("std");
const c = @cImport({
    @cInclude("love/liblove.h");
});

pub fn main() !void {
    var major: c_int = 0;
    var minor: c_int = 0;
    var rev: c_int = 0;
    var codename: [*c]const u8 = null;
    c.love_get_version(&major, &minor, &rev, &codename);
    std.debug.print("love_get_version: {d}.{d}.{d} ({s})\n", .{
        major,
        minor,
        rev,
        std.mem.span(codename),
    });

    var conf = std.mem.zeroes(c.love_Config);
    conf.identity = "zig_cimport";
    conf.title = "love-cpp Zig cImport smoke";
    conf.modules_mask = c.LOVE_MOD_MVP;
    conf.window.width = 320;
    conf.window.height = 240;

    if (c.love_init(&conf) == 0) {
        const err = c.love_get_error();
        std.debug.print("love_init failed: {s}\n", .{if (err != null) std.mem.span(err) else "unknown error"});
        std.process.exit(1);
    }
    defer c.love_quit();
}
