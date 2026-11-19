#include "logger.h"

#include <streambuf>
#include <iostream>
#include <vector>
#include <string>
namespace trainman
{
    class logger : public std::streambuf
    {
    public:
        explicit logger(std::string _prefix, std::size_t buf_size = 256) : prefix(_prefix), buffer_(buf_size)
        {
            // Set the put area pointers (beginning and end of buffer)
            setp(buffer_.data(), buffer_.data() + buffer_.size());
        }

        ~logger() override
        {
            sync(); // Flush any remaining data on destruction
        }

    protected:
        // Called when the internal buffer is full
        int_type overflow(int_type ch) override
        {
            if (flush_buffer() == -1)
            {
                return traits_type::eof();
            }
            if (!traits_type::eq_int_type(ch, traits_type::eof()))
            {
                *pptr() = traits_type::to_char_type(ch);
                pbump(1);
            }
            return ch;
        }

        // Called on std::flush or std::endl
        int sync() override
        {
            return flush_buffer();
        }

    private:
        int flush_buffer()
        {
            std::ptrdiff_t count = pptr() - pbase();
            if (count > 0)
            {
                // Replace this with your actual output logic (e.g., UART, socket, UI)
                // std::cout.write(pbase(), count);
                std::cout << "[" << prefix << "]: " << std::string(pbase(), count) << std::flush; // For demonstration, output to std::cout
                // Reset put pointer back to the start of the buffer
                pbump(-static_cast<int>(count));
            }
            return 0;
        }

        std::string prefix;
        std::vector<char> buffer_;
    };

    namespace
    {
        trainman::logger buffer_trace("TRACE");
        trainman::logger buffer_debug("DEBUG");
        trainman::logger buffer_info(" INFO");
        trainman::logger buffer_warn(" WARN");
        trainman::logger buffer_error("ERROR");
    }
    std::ostream log_trace(&buffer_trace);
    std::ostream log_debug(&buffer_debug);
    std::ostream log_info(&buffer_info);
    std::ostream log_warn(&buffer_warn);
    std::ostream log_error(&buffer_error);

}