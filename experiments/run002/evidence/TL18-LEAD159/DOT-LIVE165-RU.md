# TL18 · Live №165 — объединённый RAM профиль, готов к независимой проверке

2027-01-02. Build source 8e9a7c07136daadcb377d836fd6af46d200866fb; tree 575fd88e588b7f401777dd335280ff9e46482d24; RenkuOS pin 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. RUN002 остаётся открыт. Это не физическая приёмка и не разрешение на установку.

## Артефакты

[GitHub Actions №165](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53293385430), native job 165042667762 SUCCESS, Live job 165054657518 SUCCESS, run attempt 1.

- [Объединённый Live ISO, artifact 18466621392](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53293385430/artifacts/18466621392), original ZIP 323833406 bytes SHA-256 `82b0e6938604a6da2ae767f4de1a6a6142a9dc82484791e4ccedb4e5ee5464a9`.
- RenkuOS-N150-BCS0-Live.iso 323813376 bytes (308.81 MiB), SHA-256 `62ddc2aab85a2c5315e5b42d82918d7352d17fc824c6f1d372e7a1ffd5875fc6`.
- [Offline evidence 18466252374](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53293385430/artifacts/18466252374), ZIP 2149507 bytes SHA-256 `26793388e51ac1a5f7bc9b02348aab4de9e2a21e18f6bb8e6fd81f637c5fdb36`.
- [Native components 18464443991](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53293385430/artifacts/18464443991), ZIP 26956849 bytes SHA-256 `27a1f3f205fabd9b5791ebddeb06f168feccaf193fa279f280ee49b8e4f76eb8`.
- [CPU window №49, artifact 18464220963](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53293385552/artifacts/18464220963), ZIP 86531 bytes SHA-256 `679a5d374eb4716d895a3d55773089c8baca43ba719aa5bd71b97966d43d6d0d`.

## Независимая проверка Dot

Все четыре оригинальных архива скачаны, CRC и SHA-256 сверены с GitHub. ISO распакован без модификаций, размер и SHA точно совпадают. Runner SHA256SUMS: **174/174**, нет отсутствующих или изменённых файлов. Build/result/digest в обоих архивах побайтово совпадают.

- Native: 101 output records (16 manifests), 328 Direct source, 2 RAM pair независимо повторено, 18 RAM data, 17 BUILD rows, 36 staged desktop records совпадают с №164. Actual native control SHA 43c6cc62441b0d767a7aa2d3c8c217a5c18d805b2ac6ca9938a2d0d6497f6ade; strict same-method stop split, Start/Probe/Stop/CPU Return linked, frame/composition/window edges linked, EXECUTED=0. Host 17 RAM-control scenarios + 7 bad queries and 9 clone refusals PASS.
- `verify-live.py --ram-profile` exact source + evidence + ISO PASS including native ledger, v7 ports and peer, both QEMU report identity; no physical GPU.
- Actual ISO runtime closure independently PASS: 53 active packages identical to runner ESP inventory; 492 user ELF + 178 kernel ELF, 1700 dependency edges, 67134 strong relocated imports. Startup/capture STATIC_MATCH. Pinned stock diffutils-3.12-1 HPKG and bin/cmp exact SHA, owner/ELF/mode; PRIVATE_VA_ISO PASS, 19 suite files, 36 VA files/5 VA links, 3 driver aliases. Separate package-member comparison (historical checker with additional mandatory RAM helper as 12th target): 12 native byte matches, 17 suite source digests, all 3 RAM control binaries match separately downloaded native artifacts exactly. Stock RC2 accelerants both match immutable digests:
  - intel_extreme.accelerant 6ba2e02dde047ccac5dee55b73acf85a7b796a5b412feba6409b74a4f2d095f7
  - intel_extreme_n150.accelerant 6f279a1acce635da39331988c823aee0a705e9792f02d3ee63207db784820ef4
- Build host/CP35/staging/native/RC2, static HPKG, EFI/ESP checks PASS. Runner verifies BOOTX64.EFI byte-equal to compiled loader SHA f29ca7f3854aba0dd749dd1654a4d6dee3d501c93604009f86d5217bfdf4b314; independent downloaded ISO and exact runner log digest match.

## Два QEMU испытания — не GPU

Обе загрузки из отдельных disposable копий одного и того же образа (OVMF USB, foreign VGA). Strict passive GPU NOT_RUN 0/0 в обеих. Обе серийные трассы содержат ровно один `app_server: N150 RAM panel selected=0`, без `Failed to initialize virtual screen configuration`. Второй guest полностью прошёл 13 программных тестов, rc=0 для каждого; BView прошёл с первой попытки, screen=2048x2048, 17 samples, **1,740,800 RGB, bad_rgb=0**, совпадает независимый FNV, sync/read us 1150/2562/2562 и 3192/4723/4723. Report SHA 6f65d929134afcaa1213eea12306b1fb13c99ece2689c921e937c3fe8cd0d3e8, дополнительно прогнан текущим строгим parser. Surface/area IPC/link, EGL/softpipe, Direct loaders, 7 CPU video clips (60 pictures, 34 NV12 +26 P010, 4 show_existing) PASS. CPU49 ещё 112 CPU frames/112 GL overlays/1792 model BLTs/224 RAM rotations/448 held presents/386 crop negatives; no VCS, GPU, actual retrace or audio. QEMU не измеряет Chuwi panel, hardware render, звук или скорость на N150.

Оба foreign Desktop listings содержат пассивные reports и Home, **не N150 GPU Test**: это ожидаемая отрицательная ветка, в ней не должно быть аппаратной активации. Launcher/ready-marker в реальной N150 ветке ещё не подтверждены на target; проверены точная упаковка, static cmp и host retry/collision/no-launch. Не подменять отсутствие фактического запуска ярлыка успешным QEMU.

## Матрица и передача
- 2D BCS0: интегрирован в экспериментальные исходники и Live, отдельное offscreen Copy/Fill физически пройдено в №114/115. Оконный ускоренный путь и видимый panel на *этом* образе NOT_TESTED.
- RCS0 Mesa Iris/OpenGL и GPU-композиция: компоненты собраны и интегрированы; QEMU software-only PASS. Многокадровый физический Iris и реальные screen receipts NOT_TESTED; не выдавать мягкий рендерер за аппаратное 3D.
- VA-API/private MediaPlayer, H.264/HEVC/VP9/AV1: link, CPU corpus, transfer formats NV12/P010 и private dependency closure PASS; реальное аппаратное декодирование всех профилей, обычные файлы, AV1/AVP, hardware video/audio cadence и одновременная работа с GPU-композицией NOT_TESTED/BLOCKED. Falkon hardware decode не подтверждён.
- RC2: immutable releases сохранены, новая экспериментальная сборка отдельно, исходный поворот не изменён. Точный 90° поворот, CPU→GPU→CPU return и стабильность на Chuwi №165 ещё NOT_TESTED.
- Один образ с RAM-панелью, явной ручной активацией, retained window и автоматическим итоговым архивом; готов именно к **независимой инженерной приёмке**, не утверждён для записи/установки до решения тимлида и владельца.

Открытые физические блокеры: реальная RAM panel activation/return, Iris 6–7/36–39, обычные видеопотоки/четыре профиля, AV1 и одновременные аппаратные desktop+video, звук. Следующий шаг независимое ревью exact ISO/логов; затем один согласованный owner hardware test с возвратом и N150-Results.zip. Не менять установленную RC2. Не повторять дорогостоящую сборку этого же кандидата без нового дефекта или поручения. Код и данные, относящиеся к настоящему N150, сохранены; RUN002 не закрыт.
