#pragma once
#include "train_semaphore.h"
#include <vector>
#include <optional>

namespace trainman
{
    class module
    {
    public:
        module();

        void add_semaphore(train_semaphore _semaphore);
        std::optional<train_semaphore*> get_semaphore_by_id(uint32_t _id);
        std::vector<train_semaphore>& get_semaphores() { return semaphores; }
        uint32_t get_semaphore_count() const;
    protected:
        std::vector<train_semaphore> semaphores;
    };
}

