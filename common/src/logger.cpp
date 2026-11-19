#include "logger.h"

#include <streambuf>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
namespace trainman
{
    class logger : public std::streambuf
    {
    public:
        explicit logger(std::string _prefix, std::size_t buf_size = 256) : newline(true), prefix(_prefix), buffer_(buf_size)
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
                print_buffer(std::string(pbase(), count));
                pbump(-static_cast<int>(count));
            }
            return 0;
        }

        void print_buffer(const std::string &s)
        {
            auto it = std::find(s.begin(), s.end(), '\n');

            if (newline)
            {
                if (!prefix.empty())
                {
                    std::cout << "[" << prefix << "]: ";
                }
                else
                {
                    std::cout << "         ";
                }
            }
            std::cout << std::string(s.begin(), it);

            if (it == s.end())
            {
                std::cout << std::flush;
                newline = false;
            }
            else
            {
                std::cout << std::endl;
                newline = true;
                if (it + 1 != s.end()) {
                    print_buffer(std::string(it + 1, s.end()));
                }
            }
        }
        bool newline;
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
        trainman::logger buffer_regular("");
    }
    std::ostream log_trace(&buffer_trace);
    std::ostream log_debug(&buffer_debug);
    std::ostream log_info(&buffer_info);
    std::ostream log_warn(&buffer_warn);
    std::ostream log_error(&buffer_error);
    std::ostream log_regular(&buffer_regular);

}