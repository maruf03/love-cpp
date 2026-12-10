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

// C++
#include <string>
#include <vector>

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

love_FileType toCFileType(love::filesystem::Filesystem::FileType t)
{
	switch (t)
	{
	case love::filesystem::Filesystem::FILETYPE_FILE:
		return LOVE_FILETYPE_FILE;
	case love::filesystem::Filesystem::FILETYPE_DIRECTORY:
		return LOVE_FILETYPE_DIRECTORY;
	case love::filesystem::Filesystem::FILETYPE_SYMLINK:
		return LOVE_FILETYPE_SYMLINK;
	default:
		return LOVE_FILETYPE_OTHER;
	}
}

love_FileMode toCFileMode(love::filesystem::File::Mode m)
{
	switch (m)
	{
	case love::filesystem::File::MODE_READ:
		return LOVE_FILE_READ;
	case love::filesystem::File::MODE_WRITE:
		return LOVE_FILE_WRITE;
	case love::filesystem::File::MODE_APPEND:
		return LOVE_FILE_APPEND;
	default:
		return LOVE_FILE_CLOSED;
	}
}

love::filesystem::File *asFile(love_File *file)
{
	if (file == nullptr)
		throw love::Exception("File cannot be NULL.");
	return static_cast<love::filesystem::File *>(reinterpret_cast<love::Object *>(file));
}

love::filesystem::FileData *asFileData(love_FileData *fd)
{
	if (fd == nullptr)
		throw love::Exception("FileData cannot be NULL.");
	return static_cast<love::filesystem::FileData *>(reinterpret_cast<love::Object *>(fd));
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

LOVE_API uint8_t love_filesystem_mount_full_path(const char *archive, const char *mountpoint, love_MountPermissions permissions, uint8_t append)
{
	return love_filesystem_mount_enum(archive, mountpoint, permissions, append);
}

LOVE_API uint8_t love_filesystem_unmount(const char *archive)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[archive]() -> uint8_t {
			if (archive == nullptr)
				throw love::Exception("Archive cannot be NULL.");
			return requireFilesystem()->unmount(archive) ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_filesystem_unmount_full_path(const char *fullpath)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[fullpath]() -> uint8_t {
			if (fullpath == nullptr)
				throw love::Exception("Full path cannot be NULL.");
			return requireFilesystem()->unmountFullPath(fullpath) ? 1 : 0;
		},
		0);
}

LOVE_API love_FileData *love_filesystem_new_file_data(const void *data, size_t size, const char *filename)
{
	return love::runtime::ErrorState::guardReturn<love_FileData *>(
		[data, size, filename]() -> love_FileData * {
			if (filename == nullptr)
				throw love::Exception("Filename cannot be NULL.");
			auto *fd = requireFilesystem()->newFileData(data, size, filename);
			if (fd != nullptr)
				love::runtime::Engine::trackObjectCreated();
			return reinterpret_cast<love_FileData *>(static_cast<love::Object *>(fd));
		},
		nullptr);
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

LOVE_API uint8_t love_filesystem_append(const char *path, const void *data, size_t size)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[path, data, size]() -> uint8_t {
			if (path == nullptr)
				throw love::Exception("Path cannot be NULL.");
			requireFilesystem()->append(path, data, size);
			return 1;
		},
		0);
}

LOVE_API uint8_t love_filesystem_create_directory(const char *dir)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[dir]() -> uint8_t {
			if (dir == nullptr)
				throw love::Exception("Directory path cannot be NULL.");
			return requireFilesystem()->createDirectory(dir) ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_filesystem_remove(const char *path)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[path]() -> uint8_t {
			if (path == nullptr)
				throw love::Exception("Path cannot be NULL.");
			return requireFilesystem()->remove(path) ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_filesystem_get_info(const char *path, love_FileInfo *out_info)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[path, out_info]() -> uint8_t {
			if (path == nullptr)
				return 0;
			love::filesystem::Filesystem::Info info{};
			if (!requireFilesystem()->getInfo(path, info))
				return 0;
			if (out_info != nullptr)
			{
				out_info->size = static_cast<int64_t>(info.size);
				out_info->modtime = static_cast<int64_t>(info.modtime);
				out_info->type = static_cast<int32_t>(toCFileType(info.type));
				out_info->readonly = info.readonly ? 1 : 0;
			}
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

LOVE_API uint8_t love_filesystem_get_directory_items(const char *dir, char ***out_items, size_t *out_count)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[dir, out_items, out_count]() -> uint8_t {
			if (dir == nullptr)
				throw love::Exception("Directory path cannot be NULL.");
			std::vector<std::string> items;
			if (!requireFilesystem()->getDirectoryItems(dir, items))
				return 0;
			if (out_count != nullptr)
				*out_count = items.size();
			if (out_items != nullptr)
			{
				if (items.empty())
				{
					*out_items = nullptr;
				}
				else
				{
					char **arr = static_cast<char **>(std::malloc(items.size() * sizeof(char *)));
					if (arr == nullptr)
						throw love::Exception("Out of memory.");
					for (size_t i = 0; i < items.size(); ++i)
					{
						size_t len = items[i].size();
						arr[i] = static_cast<char *>(std::malloc(len + 1));
						if (arr[i] == nullptr)
						{
							for (size_t j = 0; j < i; ++j)
								std::free(arr[j]);
							std::free(arr);
							throw love::Exception("Out of memory.");
						}
						std::memcpy(arr[i], items[i].c_str(), len + 1);
					}
					*out_items = arr;
				}
			}
			return 1;
		},
		0);
}

LOVE_API void love_filesystem_free_directory_items(char **items, size_t count)
{
	if (items == nullptr)
		return;
	for (size_t i = 0; i < count; ++i)
		std::free(items[i]);
	std::free(items);
}

LOVE_API const char *love_filesystem_get_save_directory(void)
{
	return love::runtime::ErrorState::guardReturn<const char *>(
		[]() -> const char * {
			thread_local std::string saveDir;
			saveDir = requireFilesystem()->getSaveDirectory();
			return saveDir.c_str();
		},
		nullptr);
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
		asFile(file)->close();
	});
}

LOVE_API uint8_t love_file_is_open(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[file]() -> uint8_t {
			return asFile(file)->isOpen() ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_file_is_eof(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[file]() -> uint8_t {
			return asFile(file)->isEOF() ? 1 : 0;
		},
		1);
}

LOVE_API void *love_file_read(love_File *file, size_t *out_size)
{
	return love::runtime::ErrorState::guardReturn<void *>(
		[file, out_size]() -> void * {
			love::StrongRef<love::filesystem::FileData> fd(asFile(file)->read(), love::Acquire::NORETAIN);
			return copyFileDataToMalloc(fd, out_size);
		},
		nullptr);
}

LOVE_API uint8_t love_file_write(love_File *file, const void *data, size_t size)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[file, data, size]() -> uint8_t {
			return asFile(file)->write(data, static_cast<love::int64>(size)) ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_file_flush(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[file]() -> uint8_t {
			return asFile(file)->flush() ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_file_seek(love_File *file, int64_t pos)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[file, pos]() -> uint8_t {
			return asFile(file)->seek(static_cast<love::int64>(pos), love::Stream::SEEKORIGIN_BEGIN) ? 1 : 0;
		},
		0);
}

LOVE_API int64_t love_file_tell(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<int64_t>(
		[file]() -> int64_t {
			return static_cast<int64_t>(asFile(file)->tell());
		},
		-1);
}

LOVE_API love_FileMode love_file_get_mode(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<love_FileMode>(
		[file]() -> love_FileMode {
			return toCFileMode(asFile(file)->getMode());
		},
		LOVE_FILE_CLOSED);
}

LOVE_API int64_t love_file_get_size(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<int64_t>(
		[file]() -> int64_t {
			return static_cast<int64_t>(asFile(file)->getSize());
		},
		-1);
}

LOVE_API const char *love_file_get_filename(love_File *file)
{
	return love::runtime::ErrorState::guardReturn<const char *>(
		[file]() -> const char * {
			return asFile(file)->getFilename().c_str();
		},
		nullptr);
}

LOVE_API const void *love_file_data_get_data(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<const void *>(
		[fd]() -> const void * {
			return asFileData(fd)->getData();
		},
		nullptr);
}

LOVE_API size_t love_file_data_get_size(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<size_t>(
		[fd]() -> size_t {
			return asFileData(fd)->getSize();
		},
		0);
}

LOVE_API const char *love_file_data_get_filename(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<const char *>(
		[fd]() -> const char * {
			return asFileData(fd)->getFilename().c_str();
		},
		nullptr);
}

LOVE_API const char *love_file_data_get_extension(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<const char *>(
		[fd]() -> const char * {
			return asFileData(fd)->getExtension().c_str();
		},
		nullptr);
}

LOVE_API const char *love_file_data_get_name(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<const char *>(
		[fd]() -> const char * {
			return asFileData(fd)->getName().c_str();
		},
		nullptr);
}

LOVE_API love_FileData *love_file_data_clone(love_FileData *fd)
{
	return love::runtime::ErrorState::guardReturn<love_FileData *>(
		[fd]() -> love_FileData * {
			auto *cloned = asFileData(fd)->clone();
			if (cloned != nullptr)
				love::runtime::Engine::trackObjectCreated();
			return reinterpret_cast<love_FileData *>(static_cast<love::Object *>(cloned));
		},
		nullptr);
}

} // extern "C"
