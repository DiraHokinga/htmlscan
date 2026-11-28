# htmlscan

**Вариант №16:** Анализ HTML-страницы (библиотека `libxml2-dev`).

## Назначение
Консольная утилита для структурного и SEO/доступность-анализа HTML-документов:
- `headings` — извлечение иерархии заголовков (`h1`–`h6`) с ограничением глубины;
- `links` — извлечение всех гиперссылок (`<a href="...">`);
- `no-alt` — поиск изображений (`<img>`) без атрибута `alt` или с пустым `alt=""`.

## Зависимости для сборки
Список пакетов хранится в файле `build-deps.txt`:
```bash
sudo apt update && xargs -a build-deps.txt sudo apt install -y dpkg-dev lintian cppcheck gcovr
```

## Сборка и тестирование
Выпускная сборка:
```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release && cmake --build build/release
```

Отладочная сборка с санитайзерами (ASan, UBSan) и проверкой покрытия (`>= 70%`):
```bash
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_C_FLAGS="--coverage -fsanitize=address,undefined" \
      -DCMAKE_EXE_LINKER_FLAGS="--coverage -fsanitize=address,undefined"
cmake --build build/debug
ctest --test-dir build/debug --output-on-failure
gcovr --root . --filter src/core --fail-under-line 70 build/debug
```

Сборка установочного `.deb`-пакета в каталог `dist/`:
```bash
./build_deb.sh
```

## Установка и удаление пакета
Установка пакета с автоматическим разрешением зависимостей:
```bash
sudo apt install ./dist/htmlscan_0.2.0_amd64.deb
```

Удаление программы с сохранением конфигурации `/etc/htmlscan/htmlscan.conf`:
```bash
sudo apt remove htmlscan
```

Полное удаление вместе с конфигурационными файлами:
```bash
sudo apt purge htmlscan
```

## Запуск
```bash
htmlscan --help
htmlscan --version
htmlscan headings page.html
htmlscan headings page.html --max-level 3
htmlscan links page.html
htmlscan no-alt page.html
```

Настройка уровня заголовков по умолчанию задается в `/etc/htmlscan/htmlscan.conf` (`max_level=6`).

## Выполненные работы
- **ПР 1 (`v0.1.0`):** организован репозиторий с ветками `feature/*` и Pull Request, логика парсинга вынесена в статическую библиотеку `htmlcore`, реализован CLI и сборка `.deb`-пакета с автоматическим определением зависимостей через `dpkg-shlibdeps`.
- **ПР 2 (`v0.2.0`):** добавлены модульные и интеграционные тесты (`CTest`), статический анализ (`cppcheck`), проверка памяти (`ASan`/`UBSan`) и покрытия (`gcovr >= 70%`), настроен конвейер GitHub Actions (`build -> test -> package -> release`) и защита ветки `main`.
