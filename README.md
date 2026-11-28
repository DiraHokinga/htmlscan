# htmlscan

**Вариант №16:** Анализ HTML-страницы (библиотеки `libxml2-dev`, `libmicrohttpd-dev`).

## Назначение
Консольная утилита и HTTP-сервис для структурного и SEO/доступность-анализа HTML-документов:
- `headings` — извлечение иерархии заголовков (`h1`–`h6`) с ограничением глубины;
- `links` — извлечение всех гиперссылок (`<a href="...">`);
- `no-alt` — поиск изображений (`<img>`) без атрибута `alt` или с пустым `alt=""`;
- `serve` — запуск встроенного HTTP-сервера (`GET /`, `GET /health`, `POST /run`).

## Зависимости для сборки
```bash
sudo apt update && xargs -a build-deps.txt sudo apt install -y dpkg-dev lintian cppcheck gcovr
```

## Сборка и тестирование
```bash
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_C_FLAGS="--coverage -fsanitize=address,undefined" \
      -DCMAKE_EXE_LINKER_FLAGS="--coverage -fsanitize=address,undefined"
cmake --build build/debug
ctest --test-dir build/debug --output-on-failure
gcovr --root . --filter src/core --fail-under-line 70 build/debug
```

Сборка `.deb`-пакета в каталог `dist/`:
```bash
./build_deb.sh
```

## Запуск в режиме HTTP-сервера и в Docker
Локальный запуск сервера:
```bash
htmlscan serve --port 8080
curl -i http://localhost:8080/health
curl -i -X POST "http://localhost:8080/run?cmd=headings" -d "<h1>Заголовок</h1>"
```

Сборка и запуск контейнера через Docker или Docker Compose:
```bash
docker build -t htmlscan:0.3.0 .
docker run --rm -p 8080:8080 htmlscan:0.3.0
# или
docker compose up -d
```

## Выполненные работы
- **ПР 1 (`v0.1.0`):** организован репозиторий с ветками `feature/*` и Pull Request, логика парсинга вынесена в статическую библиотеку `htmlcore`, реализован CLI и сборка `.deb`-пакета с автоматическим определением зависимостей через `dpkg-shlibdeps`.
- **ПР 2 (`v0.2.0`):** добавлены модульные и интеграционные тесты (`CTest`), статический анализ (`cppcheck`), проверка памяти (`ASan`/`UBSan`) и покрытия (`gcovr >= 70%`), настроен конвейер GitHub Actions (`build -> test -> package -> release`) и защита ветки `main`.
- **ПР 3 (`v0.3.0`):** реализован HTTP-сервер на `libmicrohttpd` (`serve`), многоступенчатый `Dockerfile` (запуск от непривилегированного пользователя `app`), `compose.yml` и автопубликация образа в Docker Hub по тегу.
- **ПР 4 (`v0.4.0`):** создан Helm-чарт `deploy/charts/htmlscan` (`Deployment`, `Service`, `ConfigMap`, `Ingress`, `HPA`, `CronJob`, `NetworkPolicy`), настроены проверка `helm lint` / упаковка чарта в CI/CD и развертывание в Minikube.
