#ifndef CIPHERARCADE_EXPORT_H
#define CIPHERARCADE_EXPORT_H
#if defined(__GNUC__) || defined(__clang__)
#define CA_API __attribute__((visibility("default")))
#else
#define CA_API
#endif
#endif
