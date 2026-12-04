#ifndef STORAGE_HPP
#define STORAGE_HPP

namespace Storage {
    
    /**
     * @brief Realiza inicializacao do display LCD
     */
    bool setup();

    /**
     * @brief Cria e inicia a tarefa com FREE RTOS
     */
    void startStorageTask();
}

#endif