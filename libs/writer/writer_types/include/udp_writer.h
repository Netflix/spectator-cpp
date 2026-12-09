#pragma once

#include <base_writer.h>

#include <memory>
#include <string>

namespace spectator {

class UDPWriter final : public BaseWriter
{
   public:
    UDPWriter(const std::string& host, int port);
    ~UDPWriter() override;
    void Write(const std::string& message) override;
    void Close() override;

   private:
    // The Boost.Asio socket and endpoint. Defined in udp_writer.cpp, which keeps Boost out of this public header.
    struct Asio;

    std::string m_host;
    int m_port;
    std::unique_ptr<Asio> m_asio;
    bool m_socketEstablished;
    
    bool CreateSocket();
    bool TryToSend(const std::string& message);
};

}  // namespace spectator
