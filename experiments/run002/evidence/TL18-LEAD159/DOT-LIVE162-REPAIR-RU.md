# TL18 · Live №162 — классификация kernel ELF и stock cmp

2027-01-02. Parent 231ddab4033e50570cc72f932ce08a4051fd75d9, tree d4d585863208a56e3cb03df7a7ba761ac101f27b.

## Сборка №162

[Run 53276153931](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53276153931)
- Native 164987950687 SUCCESS. [Artifact 18457829045](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53276153931/artifacts/18457829045), ZIP 26,958,258 bytes SHA-256 `2ea090a03b2d09a7f8a748aa56d65c5bd08f0eca7629ac4eb7539848bef2858d`. Независимо проверены CRC, source/tree, 101 запись 16 манифестов, 328 Direct source, 2 RAM pair повтор stage, 18 RAM data, 17 BUILD rows. Native RAM/control/desktop manifests совпадают с №161; RAM_PANEL_ELF=PASS, START/PROBE/STOP/CPU_RETURN=LINKED, EXECUTED=0. Direct runtime PASS, системные символы проверяются в ISO.
- Live 164997478491: Stage 1 (предыдущий отказ №161) PASS, CP35 replay PASS, staging PASS, native build PASS, minimum-anyboot PASS, native RC2 PASS (12/12 ELF, 2/2 RC2 accelerants), package и EFI/ESP пройдены до private VA verifier. Stage 6 FAILURE `missing manual test route add-ons/kernel/drivers/bin/intel_extreme_n150_candidate`. [Evidence 18459556597](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53276153931/artifacts/18459556597), ZIP 2,113,781 bytes SHA-256 `8357f6fc67a034c203880256ebf944689588ed2ff5441cc17684c4b44350c805`, скачан, CRC и SHA проверены. Runner создал 323,813,376-byte ISO SHA-256 `ed59484db4c1934082a34a465eb90663bdde8688584c72bed0a5b9e9de2ea6d3`; не опубликован, не скачан, QEMU NOT_RUN. Не считать этот образ принятым.

## Исправление
- Независимая проверка реального ELF из Live evidence и native162 показывает один и тот же SHA `f9eb7c6cb79f7a08554b8d0ab52ec7f9564b198ea86b568e02c36a4666b1965f`, x86_64 ET_DYN, семь RAM markers присутствуют. Старое условие ошибочно требовало kernel driver в пользовательской map tree.images, из которой kernel ELF намеренно исключаются. Это дефект проверяющего кода, не доказательство работоспособности GPU.
- Раздельный kernel_images inventory сохраняет SHA классифицированных ELF; RAM panel проверяется как kernel member, с точной связью digest, архитектурой/type, executable mode, 7 markers, согласованным dev alias; обычные приложения по-прежнему проверяются через userland images. Никаких изменений GPU/DMA/VT-d/RC2.
- Упреждающе исправлена зависимость: в логе минимум №162 был coreutils, но не diffutils. Pinned upstream repository HaikuPorts/x86_64 SHA `f8a8dc5f1746b8a0fee3699ffc3d026f397722635f30f4d226f4a34ea47eab83` содержит diffutils-3.12-1. Независимо скачан официальный stock x86_64 HPKG, sha `e3e3334674c4e88fc59b062a03166a02666ab04c7283fd3bee30d533e99b4715`, cmp ELF SHA `cf6e5ac3a12ffdcf258535bd01460170edd14e582298e39b6793913f433dd041`, /bin/cmp resolves to bin/cmp, mode0755, DT_NEEDED libroot.so. Только RAM Live stage добавляет pinned diffutils через штатное AddHaikuImageSystemPackages; проверка exact minimum input, exact repo, package SHA, cmp SHA, owner, mode and ELF. Старый профиль не изменён.

## Локальные проверки
- Переигран настоящий панельный ELF в классификаторе на обоих точных артефактах: 2 PASS, 10 отказов (повреждение, маркер, header, mode, alias). Команда: `python3 -B experiments/run002/boot/media/test_ram_panel_classification.py LIVE162/native/intel_extreme_n150_candidate NATIVE162/native-desktop/intel_extreme_n150_candidate.ram`. Mock только HPKG-запись; реальный ELF не исполнялся.
- RAM/legacy test_suite_live.py PASS, 54/36 marker refusals, 5 corrupt assets each, 4 kernel-class refusals, wrong cmp provider refused. QCHECK_HOST PASS incl two crossed profiles, corpus7/35, prelaunch60, parser21/74. Проверка actual stock package статическая PASS.
- RAM cmp staging на точно воспроизведенном selector input SHA 530353c324e50a2fa94440bc0e79d90c0c6eb560ba098a994d33a21add0d0955 PASS output 8fe3d6adff8ef39183cd810cec67d1b2565242ff7d3728225184b341744e71fc, повтор отвергнут. Legacy_STAGE pin прежний, git diff --check PASS.

## Следующий шаг
Одна последовательная сборка полного RAM Live профиля. Проверить точный пакет cmp, package/closure/QEMU и ISO на новой ревизии. Не выдавать Stage 6 fail или сборку за физическую квалификацию, RC2 и поворот сохранены; 2D оконный, Iris многокадровый, четыре кодека и совместная работа требуют изолированной физической приёмки. Не устанавливать на ноутбук.
