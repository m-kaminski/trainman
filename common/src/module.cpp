#include "module.h"

trainman::module::module() : semaphores() {}

void trainman::module::add_semaphore(train_semaphore _semaphore)
{

    semaphores.push_back(_semaphore);
}

std::optional<trainman::train_semaphore*> trainman::module::get_semaphore_by_id(uint32_t _id)
{

    for (auto &semaphore : semaphores)
    {
        if (semaphore.get_semaphore_id() == _id)
        {
            return &semaphore;
        }
    }
    return std::nullopt;
}
uint32_t trainman::module::get_semaphore_count() const
{

    return semaphores.size();
}
