# Coding Style Guide

## C/C++

- Prefer Functional Style programming. Being overly object-oriented can introduce overhead due to the inherent nature of the RAII paradigm in C++.
- Only add a function for logic that would be used in more than one place
- For using external APIs and code that is abstracted, auto is your friend. Otherwise, prefer to explicitly declare types on instance variables
- Make good use of the pimpl paraidgm so that we do not clog the header space
- Do not go overboard with private member variables in classes. It can overcontrain code and make the code less robust to future feature requirements that need visitors to member data. Good code design should make it so that private variable usage can be minimized.
- Try not to go overboard with meta template programming. It makes code hard to maintain and read for humans. Templates are good, but you do not need to use the advanced template meta-programming. For this project, it does not serve a lot of value
- Try to use C++23 or greater
- Use CMake as the build system
- Use conan for managing third-party dependencies
- Make sure that their is an adapter api to bridge the targeted OS together, since C++ has different implementation for system and os libraries for common functionality. Try to prefer STL functions for siutuations like this if possible.
