#pragma once

void configurarFio(void);
bool armarFio(void);
bool fioFoiPuxado(void);
void desarmarFio(void);

enum ResultadoFio {
  FIO_SEGURO,
  FIO_AGUARDANDO,
  FIO_PUXADO
};

ResultadoFio finalizarMonitoramentoFio(void);
