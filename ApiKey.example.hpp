/*
    Template for ApiKey.hpp (the real file is in .gitignore and never gets committed).
    1. cp ApiKey.example.hpp ApiKey.hpp
    2. Paste your key from https://developer.riotgames.com (dev keys expire every 24 h)
*/
#pragma once
#include<string_view>

namespace KEY{
    inline constexpr std::string_view API_KEY = "RGAPI-xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx";
};
