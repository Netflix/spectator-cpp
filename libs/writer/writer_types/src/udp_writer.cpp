#include <udp_writer.h>

#include <logger.h>

#include <boost/asio.hpp>

namespace spectator {

struct UDPWriter::Asio
{
    // Declared first, so that it outlives the socket.
    boost::asio::io_context ioContext;
    std::unique_ptr<boost::asio::ip::udp::socket> socket;
    boost::asio::ip::udp::endpoint endpoint;
};

UDPWriter::UDPWriter(const std::string& host, int port) : 
    m_host(host), 
    m_port(port),
    m_asio(std::make_unique<Asio>()),
    m_socketEstablished(false)
{
    if (false == CreateSocket())
    {
        Logger::error("UDPWriter: Failed to create socket for {}:{} during construction", m_host, m_port);
    }
}

UDPWriter::~UDPWriter() { Close(); }

bool UDPWriter::CreateSocket() try
{
    if (m_socketEstablished)
    {
        this->Close();
    }

    boost::system::error_code ec;
    m_asio->socket = std::make_unique<boost::asio::ip::udp::socket>(m_asio->ioContext);
    m_asio->socket->open(boost::asio::ip::udp::v4(), ec);
    if (ec)
    {
        Logger::error("UDPWriter: Failed to create socket - {}", ec.message());
        return false;
    }
    
    m_asio->endpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(m_host), m_port);
    m_socketEstablished = true;
    Logger::info("UDPWriter: Socket created for {}:{}", m_host, m_port);
    return true;
}
catch (const boost::system::system_error& ex)
{
    Logger::error("UDP Writer: Boost exception: {}", ex.what());
    return false;
}

bool UDPWriter::TryToSend(const std::string& message) try
{
    boost::system::error_code ec;
    for (int i = 0; i < 3; i++)
    {
        size_t sent =
            m_asio->socket->send_to(boost::asio::buffer(message.data(), message.size()), m_asio->endpoint, 0, ec);
        if (ec || sent < message.size())
        {   
            Logger::error("UDP Writer: Failed to send message - {}, sent {} bytes out of {}", ec.message(), sent, message.size());
            continue;
        }
        return true;
    }
    return false;
}
catch (const boost::system::system_error& ex)
{
    Logger::error("UDP Writer: Boost exception: {}", ex.what());
    return false;
}

void UDPWriter::Write(const std::string& message)
{
    if (false == this->m_socketEstablished && false == this->CreateSocket())
    {
        Logger::error("UDPWriter: Failed to write message, socket not established {}:{}", m_host, m_port);
        return;
    }

    if (TryToSend(message) == false)
    {
        Logger::error("UDP Writer: Failed to send message: {}", message);
        this->Close();
    }
}

void UDPWriter::Close() try
{
    this->m_socketEstablished = false;
    if(m_asio->socket && m_asio->socket->is_open())
    {
        boost::system::error_code ec;
        m_asio->socket->close(ec);
        if (ec)
        {
            Logger::error("UDP Writer: Error closing existing socket - {}", ec.message());
        }
    }
}
catch (const boost::system::system_error& ex)
{
    Logger::error("UDP Writer: Boost exception: {}", ex.what());
}

}  // namespace spectator