## TL17 · M6 и M7

Исправлен неверный путь устройства в FFmpeg 6.1.5, реализована пользовательская библиотека renku_iHD_drv_video.so с отдельным ABI и проверкой возврата поверхностей, исправлено закрытие fd в нативном libva при ошибке завершения. Сборка DSO включена в отдельные нативные компоненты с проверкой ELF. В Live она не устанавливается. Договор, ограничения и команды в experiments/run002/media/libva/RENKU-VLD.md.

Linux amd64, GCC 14.2, UBSan, FFmpeg 7.1.6 и libva 2.22.0. bash experiments/run002/media/test-va-streams.sh RENKU_SRC LIBVA_HEADERS --host-ffmpeg7 FFMPEG_HEADERS, rc=0. Заголовки и три исходника RenkuOS получены через GitHub и проверены по Git blob. 7 клипов с 112 запросами VLD, 57 459 байт срезов, 124/124 цели, 69 повторных использований. 112 прямых переносов в очередь, 105 обменов в памяти, 7 заданных опозданий, проверены перестановки и оба поворота. Подмена ioctl только в тестовой DSO. Ядро и YUV в ней модельные. CPU_CLIP содержит независимые контрольные суммы программного декодера. Изменение размера и повреждение H.264 проверены на CPU. Хеши выхода VCS и плавность на панели отсутствуют.

bash experiments/run002/media/test-media-query.sh и bash experiments/run002/media/test-va-vld.sh LIBVA_HEADERS, rc=0. Проверены 153 сценария VLD и BCS_ONLY. git apply --check на FFmpeg a44ab44236a99ae26594fb3e14fe0c956210673d и обработка загрузчика libva 217da1c28336d6a7e9c0c4cb8f1c303968a675f1 прошли. Точные итоги в validation.log и va-transport.log.

До реализации владельца VCS и проверки физического декодирования по кадрам на N150 действуют codecs=0, vcs_submit=0 и программный резерв.

## Сборка

Вход RCS — b05004836ca00101b0f0e229446865bf76d9cfac. На момент этой записи [Live №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) в работе на отдельном SHA 35b4b2c7c7faf9ce64c60a6f4f47ccf2d3b82f4c. Нативную проверку медиа и RCS запускает следующий коммит сборочных скриптов. После него проверить verify-media.py с --player --vld, отдельно сверить настоящий ELF, исходники и сборочный журнал. ISO не содержит этой DSO.
