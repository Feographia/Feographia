// For Clang
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
// Some code
#pragma clang diagnostic pop


// For GCC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Weverything"
// Some code
#pragma GCC diagnostic pop


// For MSVC
#pragma warning( push )
#pragma warning(push, 0)  // disable all warnings, doesn't seem to work from inside a cpp, only from inside a header
#pragma warning( disable : 4081)
#pragma warning( disable : 4706 )
#pragma warning( disable : 4081 4706 )
// Some code
#pragma warning( pop )
