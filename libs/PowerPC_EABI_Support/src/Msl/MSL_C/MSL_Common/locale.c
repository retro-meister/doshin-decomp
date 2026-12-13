#include "locale.h"
#include "limits.h"
#include "stddef.h"
#include "string.h"

struct lconv __lconv = {
	".",      "",       "",       "",       "",       "",       "",
	"",       "",       "",       CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
	CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
};

char* setlocale(int category, const char* locale)
{
	if (locale == NULL || *locale == '\0' || !strcmp(locale, "C")) {
		return "C";
	}

	return NULL;
}

struct lconv* localeconv(void) { return &__lconv; }
