# Experimental N47 Sport Displays

Renderer-only prototype, not an installable CIC plugin. The Linux host preview renders the actual LVGL panel with a synthetic N47-like drive cycle; it has no vehicle data or diagnostic transport. The gauge pointers interpolate over 220 ms and hide immediately on invalid data. `sport_style.h` owns tile creation, labels, display ranges and layout. `sport_view.c` owns lifecycle and updates. Shared SDK styles remain unchanged. No ECU I/O or background work. Host test: see Build shared LVGL and test Sport Displays in installer-tests.yml. QNX build and vehicle validation remain required.

## Проверка и сборка QNX SH4

Нужны Python 3.10+, Git и QNX 6.3 с ntosh-gcc-3.3.5. Укажите QNX_HOST
и QNX_TARGET для процесса сборки. Стандартные пути Windows —
C:/QNX630/host/win32/x86 и C:/QNX630/target/qnx6.

`python tools/check_n47_qnx.py` проверяет инструменты, библиотеки
и формат временного исполняемого файла без его запуска.
`python tools/build_n47_sport.py` включает эту проверку до загрузки LVGL.

Для ручного запуска в Actions выберите N47 QNX SH4 build only и main.
Нужен изолированный одноразовый runner с меткой qnx630-sh4, настроенным SDK
и командой python в PATH. Не подключайте к публичному проекту рабочий ПК.
Без подходящего runner задание останется в очереди.

Артефакт содержит только архив n47-bench-review.zip: два SH4 ELF для
проверки, receipt.txt, manifest.json и предупреждение. Библиотеки UI и
LVGL не включены, но их SHA-256 зафиксированы в манифесте. Архив не
является установщиком; его нельзя использовать как USB-пакет для CIC.
Проверка на CIC и доступ к данным двигателя в этот этап не входят.


## Интерфейс и симуляция на Linux

Сборка интерфейса и прототипа выполняется командами из шага
Render simulated Sport Displays drive в installer-tests.yml.
Программа host_preview создаёт три кадра 1280×480 (мощность/момент,
расширенные параметры двигателя и отсутствие данных). Показания
симулируются, мощность вычисляется из оборотов и момента.
Давление в топливной рампе остаётся неизвестным. Проверка пролистывает
страницы и выходит с помощью событий iDrive. Целевая сборка и доступ
к DDE не включают симуляцию.


## Воспроизведение записей OBD

После сборки host_preview можно открыть нормализованный текстовый журнал
одного ECU, например:

```sh
LD_LIBRARY_PATH="$PWD/out/sdk/lib/linux" out/n47-preview/preview out/n47-preview tests/fixtures/n47-obd-synthetic.txt 7E8
```

Формат строк и перечень PID в docs/design/n47-diagnostics.md.
Пример содержит синтетические ответы; изображения obd-replay.ppm и
obd-stale.ppm показывают воспроизведение и исчезновение устаревших данных.
Доступ к автомобилю и передача диагностических команд не выполняются.


## Анализ уже сохранённого отчёта DDE

Если имеется ранее созданный экспериментальный экспорт
`N47_DDE_IDENTITY.TXT`, его можно проверить без подключения к автомобилю:

```sh
python tools/check_n47_identity_report.py /path/to/N47_DDE_IDENTITY.TXT
```

Вывод содержит размер и SHA-256 ответа, но не его содержимое. Проверка
не определяет версию DDE, прошивку CIC или совместимость. Отчёт ISTA имеет
другой формат и анализируется отдельно. Не добавляйте реальные отчёты в Git.
