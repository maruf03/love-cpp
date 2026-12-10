/**
 * Copyright (c) 2006-2026 LOVE Development Team
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 **/

// LOVE
#include <love/liblove.h>
#include "runtime/Engine.h"
#include "runtime/ErrorState.h"

#include "common/Exception.h"
#include "common/Module.h"
#include "filesystem/File.h"
#include "filesystem/FileData.h"
#include "filesystem/Filesystem.h"

// C
#include <cstdlib>
#include <cstring>

namespace
{

love::filesystem::Filesystem *requireFilesystem()
{
	auto *fs = love::Module::getInstance<love::filesystem::Filesystem>(love::Module::M_FILESYSTEM);
	if (fs == nullptr)
		throw love::Exception("Filesystem module is not initialized.");
	return fs;
}

love::filesystem::Filesystem::MountPermissions toCppMountPermissions(love_MountPermissions permissions)
{
	switch (permissions)
	{
	case LOVE_MOUNT_READ:
		return love::filesystem::Filesystem::MOUNT_PERMISSIONS_READ;
	case LOVE_MOUNT_READWRITE:
		return love::filesystem::Filesystem::MOUNT_PERMISSIONS_READWRITE;
	default:
		throw love::Exception("Invalid enum value: love_MountPermissions");
	}
}

love::filesystem::File::Mode toCppFileMode(love_FileMode mode)
{
	switch (mode)
	{
	case LOVE_FILE_CLOSED:
		return love::filesystem::File::MODE_CLOSED;
	case LOVE_FILE_READ:
		return love::filesystem::File::MODE_READ;
	case LOVE_FILE_WRITE:
		return love::filesystem::File::MODE_WRITE;
	case LOVE_FILE_APPEND:
		return love::filesystem::File::MODE_APPEND;
	default:
		throw love::Exception("Invalid enum value: love_FileMode");
	}
}

void *copyFileDataToMalloc(love::filesystem::FileData *fd, size_t *out_size)
{
	size_t size = fd->getSize();
	void *buf = std::malloc(size > 0 ? size + 1 : 1);
	if (buf == nullptr)
		throw love::Exception("Out of memory.");
	if (size > 0)
		std::memcpy(buf, fd->getData(), size);
	static_cast<char *>(buf)[size] = '\0';
	if (out_size != nullptr)
		*out_size = size;
	return buf;
}

} // anonymous namespace

extern "C"
{

LOVE_API uint8_t love_filesystem_mount_enum(const char *archive, const char *mountpoint, love_MountPermissions permissions, uint8_t append)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[archive, mountpoint, permissions, append]() -> uint8_t {
			if (archive == nullptr || mountpoint == nullptr)
				throw love::Exception("Archive and mountpoint cannot be NULL.");
			auto perms = toCppMountPermissions(permissions);
			if (!requireFilesystem()->mountFullPath(archive, mountpoint, perms, append != 0))
				throw love::Exception("Failed to mount '%s' at '%s'.", archive, mountpoint);
			return 1;
		},
		0);
}

LOVE_API uint8_t love_filesystem_mount_str(const char *archive, const char *mountpoint, const char *permissions, uint8_t append)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[archive, mountpoint, permissions, append]() -> uint8_t {
			if (archive == nullptr || mountpoint == nullptr)
				throw love::Exception("Archive and mountpoint cannot be NULL.");
			love::filesystem::Filesystem::MountPermissions perms = love::filesystem::Filesystem::MOUNT_PERMISSIONS_READ;
			if (permissions != nullptr && !love::filesystem::Filesystem::getConstant(permissions, perms))
				throw love::Exception("Invalid mount permissions: %s", permissions);
			if (!requireFilesystem()->mountFullPath(archive, mountpoint, perms, append != 0))
				throw love::Exception("Failed to mount '%s' at '%s'.", archive, mountpoint);
			return 1;
		},
		0);
}

LOVE_API void *love_filesystem_read(const char *path, size_t *out_size)
{
	return love::runtime::ErrorState::guardReturn<void *>(
		[path, out_size]() -> void * {
			if (path == nullptr)
				throw love::Exception("Path cannot be NULL.");
			love::StrongRef<love::filesystem::FileData> fd(requireFilesystem()->read(path), love::Acquire::NORETAIN);
			return copyFileDataToMalloc(fd, out_size);
		},
		nullptr);
}

LOVE_API uint8_t love_filesystem_write(const char *path, const void *data, size_t size)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[path, data, size]() -> uint8_t {
			if (path == nullptr)
				throw love::Exception("Path cannot be NULL.");
			requireFilesystem()->write(path, data, size);
			return 1;
		},
		0);
}

LOVE_API uint8_t love_filesystem_exists(const char *path)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[path]() -> uint8_t {
			if (path == nullptr)
				return 0;
			return requireFilesystem()->exists(path) ? 1 : 0;
		},
		0);
}

LOVE_API void love_filesystem_free(void *buf)
{
	std::free(buf);
}

LOVE_API love_File *love_filesystem_new_file_enum(const char *path, love_FileMode mode)
{
	return love::runtime::ErrorState::guardReturn<love_File *>(
		[path, mode]() -> love_File * {
			if (path == nullptr)
				throw love::Exception("File path cannot be NULL.");
			auto cppMode = toCppFileMode(mode);
			auto *f = requireFilesystem()->openFile(path, cppMode);
			if (f != nullptr)
				love::runtime::Engine::trackObjectCreated();
			return reinterpret_cast<love_File *>(static_cast<love::Object *>(f));
		},
		nullptr);
}

LOVE_API love_File *love_filesystem_new_file_str(const char *path, const char *mode)
{
	return love::runtime::ErrorState::guardReturn<love_File *>(
		[path, mode]() -> love_File * {
			if (path == nullptr)
				throw love::Exception("File path cannot be NULL.");
			love::filesystem::File::Mode cppMode = love::filesystem::File::MODE_CLOSED;
			if (mode != nullptr && !love::filesystem::File::getConstant(mode, cppMode))
				throw love::Exception("Invalid file mode: %s", mode);
			auto *f = requireFilesystem()->openFile(path, cppMode);
			if (f != nullptr)
				love::runtime::Engine::trackObjectCreated();
			return reinterpret_cast<love_File *>(static_cast<love::Object *>(f));
		},
		nullptr);
}

LOVE_API uint8_t love_file_open_enum(love_File *file, love_FileMode mode)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[file, mode]() -> uint8_t {
			if (file == nullptr)
				throw love::Exception("File cannot be NULL.");
			auto *f = static_cast<love::filesystem::File *>(reinterpret_cast<love::Object *>(file));
			return f->open(toCppFileMode(mode)) ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_file_open_str(love_File *file, const char *mode)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[file, mode]() -> uint8_t {
			if (file == nullptr)
				throw love::Exception("File cannot be NULL.");
			love::filesystem::File::Mode cppMode = love::filesystem::File::MODE_CLOSED;
			if (mode == nullptr || !love::filesystem::File::getConstant(mode, cppMode))
				throw love::Exception("Invalid file mode: %s", mode != nullptr ? mode : "NULL");
			auto *f = static_cast<love::filesystem::File *>(reinterpret_cast<love::Object *>(file));
			return f->open(cppMode) ? 1 : 0;
		},
		0);
}

LOVE_API void love_file_close(love_File *file)
{
	love::runtime::ErrorState::guard([file]() {
		if (file == nullptr)
			throw love::Exception("File cannot be NULL.");
		static_cast<love::filesystem::File *>(reinterpret_cast<love::Object *>(file))->close();
	});
}

LOVE_API void *love_file_read(love_File *file, size_t *out_size)
{
	return love::runtime::ErrorState::guardReturn<void *>(
		[file, out_size]() -> void * {
			if (file == nullptr)
				throw love::Exception("File cannot be NULL.");
			auto *f = static_cast<love::filesystem::File *>(reinterpret_cast<love::Object *>(file));
			love::StrongRef<love::filesystem::FileData> fd(f->read(), love::Acquire::NORETAIN);
			return copyFileDataToMalloc(fd, out_size);
		},
		nullptr);
}

LOVE_API int64_t love_file_get_size(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<int64_t>(
		[file]() -> int64_t {
			if (file == nullptr)
				throw love::Exception("File cannot be NULL.");
			auto *f = static_cast<love::filesystem::File *>(reinterpret_cast<love::Object *>(file));
			return static_cast<int64_t>(f->getSize());
		},
		-1);
}

LOVE_API const char *love_file_get_filename(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<const char *>(
		[file]() -> const char * {
			if (file == nullptr)
				throw love::Exception("File cannot be NULL.");
			auto *f = static_cast<love::filesystem::File *>(reinterpret_cast<love::Object *>(file));
			return f->getFilename().c_str();
		},
		nullptr);
}

LOVE_API const void *love_file_data_get_data(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<const void *>(
		[fd]() -> const void * {
			if (fd == nullptr)
				throw love::Exception("FileData cannot be NULL.");
			auto *data = static_cast<love::filesystem::FileData *>(reinterpret_cast<love::Object *>(fd));
			return data->getData();
		},
		nullptr);
}

LOVE_API size_t love_file_data_get_size(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<size_t>(
		[fd]() -> size_t {
			if (fd == nullptr)
				throw love::Exception("FileData cannot be NULL.");
			auto *data = static_cast<love::filesystem::FileData *>(reinterpret_cast<love::Object *>(fd));
			return data->getSize();
		},
		0);
}

LOVE_API const char *love_file_data_get_filename(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<const char *>(
		[fd]() -> const char * {
			if (fd == nullptr)
				throw love::Exception("FileData cannot be NULL.");
			auto *data = static_cast<love::filesystem::FileData *>(reinterpret_cast<love::Object *>(fd));
			return data->getFilename().c_str();
		},
		nullptr);
}

} // extern "C"
