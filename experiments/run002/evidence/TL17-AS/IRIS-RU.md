# TL17-AS · Mesa Iris и обмен между контекстами EGL

В Haiku-драйвере [Mesa 25.3.6](https://github.com/airos-works/mesa/tree/236dab66a36e8976c4774f49ebf828bec17f6df1)
есть iris_haiku_screen_create и поддержка 46d4 (ADL-N, adl_gt1).
Этот драйвер не заполняет QueryDriverName. Поэтому прежняя проверка
EGL_MESA_query_driver отвергала и активный Iris. Ветвь Linux сохранена.

Скрипт stage-iris.py изменяет только временную копию исходников Mesa.
Проверяются Git blob двух исходных файлов. Глобальный экспорт символов
libEGL не меняется. На Haiku eglGetProcAddress возвращает частную функцию
eglRenkuIrisCurrentDeviceV1. Создание экрана i915 через Iris должно пройти
успешно. Функция проверяет текущий контекст и тождество его pipe_screen
с экраном дисплея. Для каждого вызова она использует сохранённый Iris
дескриптор winsys через get_screen_fd. Новый узел не открывается.
Дескриптор и идентификатор файла не возвращаются клиенту и не журналируются.

DEVICE_INFO из [libdrm](https://github.com/airos-works/libdrm/tree/9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6)
сверен с [обработчиком i915](https://github.com/airos-works/linux-drm/blob/c3868fd2a083db7d5efa9355c82e9bcb248cf1b3/haiku/i915/driver.cpp#L1132-L1165).
Принимается только render, 0000:00:02.0, 8086:46d4, 1e50:8039, rev 00,
030000, с действующим идентификатором и без display_lost. Клиент дополнительно
проверяет Intel и Mesa Intel. Эта проверка выбора драйвера не заменяет
квитанцию ядра о выполнении конкретного пакета команд.

## Воспроизведение на Linux

Использованы исходные файлы по указанным ревизиям. LIBDRM_HEADERS содержит
drm.h, drm_mode.h и drm_haiku.h из include/drm, MESA содержит исходную
структуру src/egl и include. Перечни Git blob находятся в rcs/mesa.git и
tests/run002-iris/libdrm.git. Повтор с KHRONOS_HEADERS из комплекта TL17
также поддерживается.

```sh
export KHRONOS_HEADERS="$MESA/include"
bash tests/run002-iris/check.sh "$LIBDRM_HEADERS" "$MESA"
bash experiments/run002/rcs/test-gl-exchange.sh
bash tests/run002-mesa-present/check.sh
bash tests/run002-mesa-present/check.sh --scalar
```

* iris.log содержит результат сборки и запуска фрагмента EGL на C и C++
  с настоящими заголовками libdrm и тестовыми структурами EGL и ioctl.
  Проверены привязка текущего экрана, C ABI, 16 несовпадений полей и
  повторное применение скрипта. Ветка Haiku клиента прошла проверку синтаксиса
  компилятором Linux. Полная библиотека Mesa для Haiku здесь не собиралась.
* Клиент iris-client.cpp выполняет реальные вызовы OpenGL 3.3, GLSL, VBO
  поперёк границы 4096, общую текстуру FBO, двусторонние GLsync и чтение
  через PBO. Два открытия EGL, четыре контекста, 32 кадра, независимая
  сверка 32 768 пикселей и отказ при устаревшем номере кадра прошли на
  llvmpipe. Флаг --require-iris на Linux намеренно возвращает 77.
* exchange.log содержит последние строки проверки 128 пакетов. present.log
  и present-scalar.log фиксируют по 24 кадра обмена BO и 12 выводов CPU.
  Все четыре команды завершились с кодом 0.

## Автономный клиент в сборке компонентов

Обычная libGL Haiku может пользоваться диспетчером BGLView. Поэтому клиент
загружает отдельную libEGL_n150.so.1 и разрешает 50 функций GL через её
eglGetProcAddress. В Linux применяется обычная libEGL.so.1. Прямых зависимостей
от libGL и libEGL в ELF нет. Замена библиотеки неполной версией проверена
отдельно. Все 10 файлов для проверки получены из GitHub по указанным ревизиям.
После успешной integration/build-native.sh выполняется отдельная команда.

```sh
bash experiments/run002/rcs/build-iris-client.sh "$PWD/os-full" "$PWD/out/native-iris"
(cd out/native-iris && sha256sum -c IRIS.sha256)
```

Контейнер использует SDK из haiku_devel.hpkg и libroot той же сборки.
Целевой ELF не запускается. Контейнер и нативный SDK локально отсутствуют.
Для локальной проверки использованы синтаксический разбор shell, YAML,
компиляция на Linux с целевыми заголовками Khronos и проверка Git blob.

## Отдельная сборка Mesa в Haiku

На машине сборки Haiku x86_64 нужны Meson от 1.4, Ninja, компиляторы C11 и
C++17, заголовки Haiku, Python с Mako и PyYAML, pkg-config, zlib, expat,
flex, bison, Git, binutils, sha256sum и собранные для этой машины mesa_clc
и vtn_bindgen2 той же версии. Хеши обеих программ сохраняются в inputs.txt.
Оба проекта объявляют MIT. Для распространения нужны исходные уведомления,
индивидуальные лицензии файлов и каталог licenses дерева Mesa. Скрипт
сохраняет оба исходных дерева и устанавливает файлы в отдельный prefix
нового каталога. Системные файлы и драйвер ядра он не меняет.

```sh
bash experiments/run002/rcs/build-iris-native.sh "$PWD/isolated-haiku-iris"
```

Проверен отказ на Linux с кодом 77, до создания каталогов. Полная команда
на Haiku не выполнялась. Вызов клиента на Haiku требует доступности
libEGL_n150.so.1 и той же libdrm.so.2 из частного prefix.

Запуск --require-iris на ноутбуке отложен до независимой приёмки и решения
владельца. Для рабочего Iris ещё необходим единый поставщик i915 DRM,
включая GEM, MMAP_OFFSET, EXECBUFFER2 и синхронизацию. Имеющийся узел
n150_render не предоставляет такой ABI. Установка второго владельца GPU,
нативное выполнение Iris, физический RCS0 и scanout не проводились.
