#ifndef ACQUISITION_HPP
#define ACQUISITION_HPP

namespace Acquisition {

    /**
     * @brief Realiza incializacao dos sensores
     */
    bool setup();

    /**
     * @brief Cria e inicia a tarefa com FREE RTOS
     */
    void startAcquisitionTask();
}

#endif