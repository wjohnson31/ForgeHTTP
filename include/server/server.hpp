#pragma once
namespace forgehttp { class Server { public: virtual ~Server() = default; virtual int run() = 0; }; }
