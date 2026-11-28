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
sudo apt update && xargs -a build-deps.txt sudo apt install -y dpkg-dev lintian
```

## Сборка из исходного кода и сборка deb-пакета
Сборка бинарного файла для локальной проверки:
```bash
cmake -S . -B build && cmake --build build
```

Сборка установочного `.deb`-пакета в каталог `dist/`:
```bash
./build_deb.sh
```

## Установка и удаление пакета
Установка пакета с автоматическим разрешением зависимостей:
```bash
sudo apt install ./dist/htmlscan_0.1.0_amd64.deb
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
