#pragma once

#include <base_writer.h>

#include <chrono>
#include <string>
#include <memory>

namespace spectator {

class UDSWriter final : public BaseWriter
{
   public:
    // receiverFullWait: how long Write() may wait for the receiver to make room when its queue is full, before the
    // message is given up as a failed send. Linux makes the sender wait in that case; macOS fails the send with
    // "no buffer space" instead, and Write() then retries for this long. With the default of zero such a send fails
    // at once, like any other error.
    UDSWriter(const std::string& socketPath,
              std::chrono::milliseconds receiverFullWait = std::chrono::milliseconds::zero());
    ~UDSWriter() override;
    void Write(const std::string& message) override;
    void Close() override;

   private:
    // The Boost.Asio socket and endpoint. Defined in uds_writer.cpp, which keeps Boost out of this public header.
    struct Asio;

    std::string m_socketPath;
    std::unique_ptr<Asio> m_asio;
    bool m_socketEstablished;
    std::chrono::milliseconds m_receiverFullWait;
    
    bool CreateSocket();
    bool TryToSend(const std::string& message);
};

}  // namespace spectator
