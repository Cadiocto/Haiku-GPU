# TL18 · Нативная сборка №160 · проверка Дота

**SUCCESS** [run 53266298954](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53266298954), job 164956469033. Live job 164968287898 SKIPPED. Коммит a8eb820cb3cc65f57fab0aa58cc2566e4eb6441a, tree 4b6f066097dc5c9e3035c3c16f70da50d0971b02, attempt 1; RenkuOS pin 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. [Оригинальный ZIP компонентов](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53266298954/artifacts/18454526949), 26 953 678 байт, SHA-256 `196130265b87bf7fb26969616d9330144557a27fd10e3d7dc758fcd6d8936873`, совпадает с GitHub digest. CRC и source.txt проверены. Это не ISO. Уже сохранённый более новый 7f55000 с восстановлением ярлыка не входит в эту сборку.

## Проверено независимо
- 101 запись 16 манифестов бинарников/потоков, все 328 исходников Direct из tar. Дополнительно 2+18 SHA staged RAM pair/data, 17 записей BUILD.txt, побайтово совпал N150-Run.sh. Пересобраны все 20 файлов пары и данных с точного Git a8eb820, совпадение полного дерева. `HOST_RAM_SUITE PASS 79`, `HOST_RAM_RETURN PASS 6/73/79/4`, `NATIVE_BOUND_WINDOWS=PASS`, `NATIVE_RAM_PAIR=PASS`, `NATIVE_PANEL_CONTROL=PASS`, `NATIVE_DESKTOP_COMPONENTS=PASS`, native tile profile flag 1. Kernel/console compiled, native markers, no live target execution.
- Воссозданы независимо четыре манифеста app_server из 19 исходных файлов закреплённого upstream и точных стадий проекта (32 base / 33 bound / 34 RAM / 36 control). Все байты манифестов совпали. Воссозданы 5 panel-ram, 5 ram-report, 1 консольный вход, сверены с манифестами. При сравнении применялся штатный код стадий; не исполнялся код ядра. Логи verified-*.log. 4 входа Iris client из tar точно совпадают с Git. Native Direct private closure PASS, EGL 4/VA 8/IP/HCP ABI; системные символы DEFERRED_TO_ISO. Никакого звука/панели/аппаратного исполнения.
- Независимая повторная проверка оригинальных №157/158/159 с архивным verify-builds.py: 96/98/85 records, 328 Direct source каждый, CRC/size/source/attempt verified. №159 остаётся FAILURE (два GNU cp -n предупреждения rc0), №158 не содержит поздний control. NATIVE RAM SET №160 впервые содержит управление и связанный native комплект.

| Бинарник №160 | SHA-256 |
|---|---|
| app_server.control | abcce31f18a336ded2d72e467c4215319c8e42732738e92e39329a6960a63700 |
| n150_desktop_run.control | 09d7f8bdcda5ada2176999de8a5570cfa600d055ccecc54fce85ac9eda1b3118 |
| n150_suite_report.control | df88074d030f9672876c13d01491e3951a7e7e62f14f7402580780c5acf6cc2d |
| intel_extreme_n150_candidate.ram | f9eb7c6cb79f7a08554b8d0ab52ec7f9564b198ea86b568e02c36a4666b1965f |
| kernel_x86_64 | d2210bca5216a5f85476b5da5c519d08d69be86187052bad2a1cf0643ead1381 |
| n150_offscreen_review | d2e87781d8af0cdf27245237295f21ec971f817c43ca5b2df46397254d066588 |

All inspected ELF64 AMD64. Installation 0, target execution 0. No new physical status. Need actual RAM profile Live assembly and exact package/boot proof, `cmp` availability for new 7f55000, genuine presentation/return, Iris requests 6–7 and 36–39, actual codecs including AV1 (disabled), ordinary file route, concurrent BCS/VCS, physical audio/video. Do not equate retained BScreen pixels with panel scanout, or sequential AVC I/P probe with overlap. RC2/rotation untouched. Live HOLD. Independent hardware acceptance performed only by owner/lead.
