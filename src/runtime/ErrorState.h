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

#ifndef LOVE_RUNTIME_ERRORSTATE_H
#define LOVE_RUNTIME_ERRORSTATE_H

// LOVE
#include <love/liblove.h>

// C++
#include <exception>
#include <string>

namespace love
{
namespace runtime
{

class ErrorState
{
public:

	static void setError(const char *message);
	static void setError(const std::string &message);
	static const char *getError();
	static void clearError();

	static void setErrorCallback(love_ErrorCallback cb, void *userdata);
	static void notifyErrorCallback(const char *message);
	static void notifyIfLatched();
	static void reportWarning(const char *message);

	template <typename Fn>
	static bool guard(Fn &&fn) noexcept
	{
		try
		{
			fn();
			return true;
		}
		catch (const std::exception &e)
		{
			setError(e.what());
			return false;
		}
		catch (...)
		{
			setError("Unknown C++ exception");
			return false;
		}
	}

	template <typename Ret, typename Fn>
	static Ret guardReturn(Fn &&fn, Ret fallback) noexcept
	{
		try
		{
			return fn();
		}
		catch (const std::exception &e)
		{
			setError(e.what());
			return fallback;
		}
		catch (...)
		{
			setError("Unknown C++ exception");
			return fallback;
		}
	}

}; // ErrorState

} // runtime
} // love

#endif // LOVE_RUNTIME_ERRORSTATE_H
