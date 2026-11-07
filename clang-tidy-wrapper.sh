#!/bin/bash
#exec clang-tidy --load=/usr/lib/ClazyClangTidy.so "$@"
exec clang-tidy --load=ClazyClangTidy.so "$@"
