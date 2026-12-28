# Нативная сборка после AF и AJ

В архив добавлены три объекта. Обязательны FrameRing::stage/observe/uncertain, NativeRcsDma::prepare/refreshStatus/drop, NativeRcsWindow::callbacks и planRcsWindow. Сверяются 14 членов, вызовы в статической библиотеке не доказывают их работу в Live. В нативную квалификацию до cross build добавлены проверки RCS_DMA и RCS_WINDOW.

Локально выполнены на Linux amd64 с кодом 0

```bash
ASAN_OPTIONS=detect_leaks=0 bash experiments/run002/integration/check-host.sh "$MEDIA"
bash tests/run002-rcs-window/check.sh
bash tests/run002-rcs-dma/check.sh
CPATH="$EGL/api" bash experiments/run002/research/tl17-window/present/check.sh
```

Первая команда использует минимальное дерево MediaPlayer с тремя исходниками менеджера и каталогом video из закреплённого RenkuOS. При незаданных заголовках EGL нет системного egl.h. Включены заголовки Khronos. У среды хоста LeakSanitizer несовместим с ptrace, выключена только проверка утечек. Результат по общему выводу повторяет кадры Xvfb №6 без окна, llvmpipe. Физических результатов нет.
