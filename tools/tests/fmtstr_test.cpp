// Standalone regression for variadic forwarding. The formatting backend is
// the standard CRT so this test does not depend on an Alien Swarm archive.
#include "tier1/fmtstr.h"
#include <cstring>
#include <cstdio>

int _V_strlen(const char *text)
{
    return static_cast<int>(strlen(text));
}

int V_vsnprintf(char *output, int size, const char *format, va_list args)
{
    return vsnprintf(output, size, format, args);
}

static CFmtStr Forward(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    CFmtStr result;
    result.VSprintf(format, args);
    va_end(args);
    return result;
}

int main()
{
    CFmtStr message("%s %d %.2f", "Portal", 2, 1.25);
    if (strcmp(message, "Portal 2 1.25")) return 1;
    if (strcmp(Forward("%d %s %.1f", 17, "forwarded", 2.5), "17 forwarded 2.5")) return 2;
    message = "100% %s literal";
    message.Append(" + %n literal");
    if (strcmp(message, "100% %s literal + %n literal")) return 3;
    message.sprintf("%d", 3);
    message.AppendFormat("/%d", 4);
    if (strcmp(message, "3/4")) return 4;
    CFmtStrN<5> shortMessage("%s", "abcdef");
    if (strcmp(shortMessage, "abcd")) return 5;
    CFmtStrN<1> empty("%s", "a");
    if (empty.Access()[0]) return 6;
    puts("Formatter forwarding, literal percent strings, appending and truncation passed.");
    return 0;
}
