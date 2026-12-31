# Dot · TL18 · независимая перепроверка после №148

Основа [6fd37efd4a01162fc2e6d3bd1f27d03988de9837](https://github.com/Cadiocto/Haiku-GPU/commit/6fd37efd4a01162fc2e6d3bd1f27d03988de9837), заключение TL: ISO №148 по байтам PASS, физический HOLD. Действующий RC2 не меняется. Никаких физических действий.

## Воспроизведение

Заново получен Iris #40 artifact `18266451843` (run 52812280969). SHA-256 ZIP `6518c932990b7a16e1da0eb49a8bf52e5029223dce541b5d7fc391f369c9a3a2` совпала; `sha256sum --quiet -c SHA256SUMS` PASS. Выполнены `python3 -B experiments/run002/evidence/TL18-LEAD148/check-iris-transitions.py experiments/run002 "$I40"` и `bash experiments/run002/evidence/TL18-LEAD148/check-clean-return.sh experiments/run002 "$I40"`, rc=0 оба. 8/8 трасс по 35 XREQ: первый изолированный отказ profile guard на запросе 6, 5-й reader 1288 B для uncompressed, 1680 B для cold-renew. COMMAND_VALIDATION=NOT_RUN, GPU=NOT_RUN. Четыре чистых синтетических отказа различены, четыре отсутствующих RETURN отклонены. Это повтор старого дефекта, не исправление Iris.

## Реальное исправление независимого анализатора результата

`owner-13/review-suite.py::terminal` раньше сопоставлял итоговый `final.log` только с ранним `kernel.log`/`mixed-kernel.log`. Изменённый более поздний `hcp-kernel.log`, `vld-start.log` или `vld-kernel.log` мог оставить `release.restored=true` у отдельно отклонённого отчёта. Это неоднозначное доказательство возврата. Теперь terminal до отметки restored требует точную неизменность всех присутствующих кумулятивных снимков по порядку, затем строгое добавление финального события к последнему снимку. Прежние проверки владельца, seq, статуса, единственного END, отсутствия новых отправок и отказов сохранены. Изменение только в независимом анализаторе; не разрешает или запускает никаких GPU операций.

Изолированный replay: исходная функция приняла 3 противоречивых снимка как restored; новая отвергла все 3, положительный пример остался равен. Полный `python3 -B experiments/run002/research/tl18-coordination/owner-13/test-review-suite.py` rc=0: archives=14, negative=204 (ранее 201), rate_boundaries=12; cold negative=14; MODEL=1 GPU=NOT_RUN. Это проверка отчёта, а не аппаратный STOP. Следующее: безопасное решение двух основных блокеров параллельно с пользовательским видео; отдельный CI только после содержательной интеграции. Не ослаблять защиту для допуска, №148 HOLD.

SHA-256 лога полной регрессии `62daa58e60eb278479af9b87c2fc3aee381e1eac5624b8d4b4fc7481a1ca35ca`.
