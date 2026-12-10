#include <love/liblove.h>

#include <stdio.h>

/* Verify all public ABI enums are 4 bytes (32-bit int) and reject -fshort-enums. */
_Static_assert(sizeof(enum love_ModuleBits) == 4, "love_ModuleBits must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_EventType) == 4, "love_EventType must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_Key) == 4, "love_Key must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_Scancode) == 4, "love_Scancode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_DrawMode) == 4, "love_DrawMode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_ArcType) == 4, "love_ArcType must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_BlendMode) == 4, "love_BlendMode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_BlendAlphaMode) == 4, "love_BlendAlphaMode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_FilterMode) == 4, "love_FilterMode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_SourceType) == 4, "love_SourceType must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_FileMode) == 4, "love_FileMode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_MountPermissions) == 4, "love_MountPermissions must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_MessageBoxType) == 4, "love_MessageBoxType must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_FullscreenType) == 4, "love_FullscreenType must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_PixelFormat) == 4, "love_PixelFormat must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_Renderer) == 4, "love_Renderer must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_JoystickHat) == 4, "love_JoystickHat must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_VsyncMode) == 4, "love_VsyncMode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_AlignMode) == 4, "love_AlignMode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_LineStyle) == 4, "love_LineStyle must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_LineJoin) == 4, "love_LineJoin must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_StackType) == 4, "love_StackType must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_CompareMode) == 4, "love_CompareMode must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_StencilAction) == 4, "love_StencilAction must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_SourceUnit) == 4, "love_SourceUnit must be 4 bytes (compile without -fshort-enums)");
_Static_assert(sizeof(love_FileType) == 4, "love_FileType must be 4 bytes (compile without -fshort-enums)");

int main(void)
{
	printf("PASS: all 26 public ABI enums are 4 bytes (sizeof(love_Key) = %zu)\n", sizeof(love_Key));
	return 0;
}
