// What the two renderers export.
#ifndef DX7_DX7API_H
#define DX7_DX7API_H

#ifdef PORT
#define DX7_API
#else
#define DX7_API __declspec(dllexport)
#endif

#endif
