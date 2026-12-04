#ifndef DISPLAY_HPP
#define DISPLAY_HPP

namespace Display {

    /**
     * @brief Realiza inicializacao do display LCD
     */
    void setup();

    /**
     * @brief Cria e inicia a tarefa com FREE RTOS
     */
    void startDisplayTask();
}

#endif