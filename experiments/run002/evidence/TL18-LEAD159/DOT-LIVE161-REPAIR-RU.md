# TL18 · Live №161: проверка согласованного профиля загрузки

2027-01-02. Parent: 00b4af8e3272f09fea060c9e513890e1b36e1aa2.

## Результат №161

- [Сборка](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53271928105), native job 164974341818 SUCCESS. [Артефакт 18455608216](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53271928105/artifacts/18455608216), ZIP SHA-256 `9b27899c3135e01dc7c0a5fb206fb4fa69c3596f8e62dd3dc27711f6a6ef84d4`. Проверены CRC, source/tree/attempt, 101 запись 16 манифестов, 328 исходников Direct, 2 RAM pair, 18 RAM data, 17 BUILD rows, повтор staging. RAM_PANEL_ELF=PASS, START/PROBE/STOP/CPU_RETURN=LINKED, EXECUTED=0. CPU window №45 [артефакт 18454499994](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53271928107/artifacts/18454499994), SHA-256 `53b7bf8dfe9fb7c5ddc46425fbdeeb1e2f7ae1c2308eec7c84b9138b1c85eaf1`, 21 SHA, 112 CPU frames/112 overlays; GPU NOT_RUN.
- Live job 164983262628 FAILURE в Stage 1 до упаковки. [Диагностика 18456222521](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53271928105/artifacts/18456222521), ZIP SHA из лога раннера `bd069bad9679e72072548109ecf7592e784146f49934017b704f40c990b0b6e5`, не независимо скачан. Исключение `ValueError: unexpected or already patched UserBootscript` (tests/run002-bview/check.py:177 → guest_probes.py:359 → pristine). ISO не создан.
- Причина: fixture собирал только legacy capture, а реальный verifier с N150_RAM_PROFILE=1 правильно требует RAM capture. Локально воспроизведено с exit 1. После согласования fixture выявлена вторая проблема: библиотечный вызов stage-ram-suite печатал две строки SHA в машинно-читаемый отчет, нарушая ожидаемые ровно две строки QEMU_BVIEW/QEMU_PROBES.
- Исправление: test fixture берет тот же pinned профиль, отдельно отвергает подмену boot capture даже с правильным report; stage() получает report=False исключительно при библиотечном вызове ram_pair(), CLI по-прежнему выводит оба SHA. Проверки Git blob, shell syntax, точного boot prefix/tail, отчёта, файлов и ошибок неизменны.

## Проверки

Pinned upstream 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, UserBootscript SHA-256 77506ec3e3711f29b8433dd31442ad128b0e511cd4bb3c39b5a957ea00c1dd4b.

```sh
N150_RAM_PROFILE=1 bash tests/run002-bview/check.sh PINNED_OS
N150_RAM_PROFILE=0 bash tests/run002-bview/check.sh PINNED_OS
N150_RAM_PROFILE=0 python3 -B experiments/run002/boot/media/test_guest_probes.py
```

Оба BView режима PASS: 17 RGB images, 18 read faults, 4 GL images/102400 pixels/12 refusals, 4 crossed profile refusals (RAM/legacy × Mesa on/off), 10 Direct report mutations, 8 startup report mutations, five wakeup controls. QCHECK_HOST PASS (2 crossed profiles, corpus 7/35, prelaunch 60, parser 21/74, file/staging). Оба BView режима повторены с ASan+UBSan (detect_leaks=0), PASS. CLI staging по-прежнему выводит точные SHA N150-Run.sh 1ceb603284b15b060b584fa50928033389cfc4978a12560adee06bba96ee2b74 и live-capture-bcs0.sh 119fecbaae2c6dbdf6fe0165fca94d6a29f3859bc65fc68f77087043e42192cc. git diff --check PASS. Это host fixtures, не QEMU, не исполнение GPU.

## Дальше

Одна последовательная пересборка полного RAM Live профиля после локальной проверки; exact package/boot/static/foreign QEMU и cmp provider обязательны. Сохранены RC2, поворот, все предыдущие native/desktop/engine исходники, ни один допуск GPU не изменён. Physical N150 NOT_RUN, фактическое полное ускорение 2D/3D/composition/video остаётся открытым.
