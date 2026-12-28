# TL18-A · контроль №122 и нативная сборка

Linux x86_64. На 6f8274c215c520de75c53580149a4b7f78fba631 после 14ef3a79 ровно один коммит, 16 файлов. Проверено дерево ab83791992ff4f9d97a522dc3cf84a5cc9beb2d4. Исходный профиль №122 остаётся отрицательным контролем. Выполнены с кодом 0 следующие команды.

```bash
# В комплекте TL18
bash tools/verify.sh
# В дереве проекта
python3 -B experiments/run002/evidence/TL18-122/probe122.py .
bash experiments/run002/media/test-media-query.sh
bash -n experiments/run002/rcs/ci-iris-cross.sh
python3 -c "import yaml,sys; [yaml.safe_load(open(p)) for p in sys.argv[1:]]" .github/workflows/{n150-components,n150-offline-pipeline}.yml
```

Коммит с меткой `[components only]` запускает изолированную сборку с сохранением логов без изготовления диагностического Live. Для полного графического стека проверяются elf-зависимости целевой системы и символы Iris. Квалификация завершается отдельно. Нативное исполнение и аппаратная работа в этом отчёте не проверены.
