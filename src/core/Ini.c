#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "Ini.h"
#include "Platform.h"

static char *trim(char *text) {
    char *end;

    while(*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n')
        ++text;

    end = text + strlen(text);
    while(end > text && (end[-1] == ' ' || end[-1] == '\t' ||
                         end[-1] == '\r' || end[-1] == '\n'))
        --end;

    *end = '\0';
    return text;
}

static void stripInlineComment(char *text) {
    char *cursor = strpbrk(text, ";#");

    if(cursor != NULL) *cursor = '\0';
}

static void lowercase(char *text) {
    for(; *text != '\0'; ++text)
        *text = (char)tolower((unsigned char)*text);
}

bool iniParseFile(const char *path, IniHandler handler, void *user) {
    char line[512];
    char section[64] = "";
    size_t sectionIndex = 0;
    FILE *file = platformFileOpen(path, "r");

    if(file == NULL) return false;

    while(fgets(line, sizeof line, file) != NULL) {
        char *text;
        char *separator;

        stripInlineComment(line);
        text = trim(line);

        if(*text == '\0') continue;

        if(text[0] == '[') {
            char *close = strchr(text, ']');

            if(close == NULL) continue;

            *close = '\0';
            ++sectionIndex;
            snprintf(section, sizeof section, "%s", trim(text + 1));
            lowercase(section);
            continue;
        }

        separator = strchr(text, '=');
        if(separator == NULL || section[0] == '\0') continue;

        *separator = '\0';
        {
            char *key = trim(text);
            char *value = trim(separator + 1);

            lowercase(key);
            handler(user, sectionIndex, section, key, value);
        }
    }

    fclose(file);
    return true;
}
