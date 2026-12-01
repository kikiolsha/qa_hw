# Pizza Delivery API tests - C++23

Автотесты работающего HTTP API [NZRV-88/TestProject](https://github.com/NZRV-88/TestProject).
Тестируется создание, чтение, изменение статусов, отмена, полное удаление заказов
и отдельный Seminar Workflow API. Java-код приложения не изменяется.

## Зависимости

- GCC 14+ с libstdc++ соответствующей версии, либо другой компилятор и стандартная
  библиотека с `std::expected`, его `and_then`/`transform`/`transform_error` и `std::format`.
  CMake проверяет эти возможности при конфигурации.
- CMake 3.25+, Ninja, development-пакет libcurl 7.85+.
- Docker с Compose v2; curl, Bash - для автоматического запуска окружения.
- Node.js 20+ и совместимый npm, Java 17+ - для Allure CLI.
- GoogleTest 1.14+ и nlohmann/json 3.12+: CMake использует установленные пакеты,
  иначе скачивает GoogleTest **1.17.0** и JSON **3.12.0**.

## Быстрый запуск в отдельном окружении

Команды выполняются из папки `api-tests`. Рядом должен находиться `TestProject`:

```bash
git clone https://github.com/NZRV-88/TestProject.git ../TestProject

bash scripts/run-tests.sh
```

Скрипт собирает тесты, устанавливает инструменты отчётности, поднимает отдельные
API и PostgreSQL на порту **18081**, ждёт готовности, очищает старые результаты,
запускает тесты и генерирует `allure-report/`, в том числе при падениях.
По завершении удаляются только созданные этим запуском контейнеры и volume.
Окружение для ручного изучения на `18080` остаётся независимым.

**Полный прогон сейчас завершается с ненулевым кодом:** три теста `KnownDefects`
воспроизводят ошибки исходного приложения. Это ожидаемое обнаружение багов,
а не успешное прохождение этих проверок. Для отдельного прогона остальных сценариев:

```bash
TEST_PRESET=contract bash scripts/run-tests.sh
```

Свободный порт можно выбрать через `TEST_API_PORT=18082`. Для параллельных запусков
нужны разные порты; Compose projects и volumes скрипт создаёт отдельно автоматически.

## Ручной запуск

```bash
cmake --preset debug
cmake --build --preset debug --parallel 3

ctest --test-dir build/debug -L unit --output-on-failure

docker compose -p qa-hw2-tests -f compose.test.yml up -d --build

curl --noproxy '*' --fail http://localhost:18081/orders

export API_BASE_URL=http://localhost:18081
export ALLURE_RESULTS_DIR="$PWD/allure-results"

ctest --preset contract
ctest --preset all

./build/debug/api_tests --gtest_filter='CreateOrder.*'
./build/debug/api_tests --gtest_filter='KnownDefects.*'

docker compose -p qa-hw2-tests -f compose.test.yml down --volumes
```

`ctest` показывает три запуска бинарников: `support_unit`, `api_contract`,
`known_defects`. Это не количество отдельных GoogleTest-сценариев.
`--gtest_list_tests` работает без сервера и не создаёт результаты.
Тесты независимы по данным, но не очищают всю БД через HTTP: доставленные заказы
удалять запрещено. Для чистой базы используйте автоматический скрипт.

## Конфигурация

| Переменная | Значение по умолчанию | Назначение |
|---|---|---|
| `API_BASE_URL` | `http://localhost:18081` | Адрес тестируемого API |
| `API_REQUEST_TIMEOUT_MS` | `5000` | Общий таймаут запроса |
| `API_CONNECT_TIMEOUT_MS` | `1000` | Таймаут соединения |
| `ALLURE_RESULTS_DIR` | `allure-results` относительно cwd | Каталог результатов |
| `TEST_API_PORT` | `18081` | Порт Compose / автоматического скрипта |
| `BUILD_JOBS` | `3` | Параллелизм сборки в скрипте |
| `TEST_PRESET` | `all` | `all` либо `contract` для скрипта |

Невалидная конфигурация и недоступный API останавливают runner до тестов с кодом `2`.
Ошибка записи отчёта также даёт код `2`; успешные проверки не скрывают потерю отчёта.
HTTP `4xx/5xx` возвращаются как обычные `HttpResponse`; транспортные ошибки -
`std::unexpected<Error>`. Автоматических повторов POST/PATCH/DELETE нет.

## Архитектура

```text
tests/*_test.cpp Сценарии и ожидаемые бизнес-результаты
tests/data/ Типизированные валидные DTO и негативные JSON payloads
tests/support/ GoogleTest fixture, подготовка заказа в нужном статусе
src/clients/ OrdersClient, WorkflowClient - маршруты и операции API
src/http/ HTTP на libcurl; RAII; таймауты; кодирование URL
src/contracts/ Поля и типы ответов, независимо от GoogleTest
src/config/ Чтение и валидация переменных окружения
src/core/ Result<T> = std::expected<T, Error>
src/reporting/ GoogleTest listener → файлы Allure и HTTP-вложения
tests/unit/ Проверки конфигурации, кодирования URL и контрактов
```

`JsonSerializable` ограничивает шаблонную отправку JSON. Типизированные DTO
сериализуются через `to_json`; негативные проверки могут передавать произвольный
JSON и сырые строки. Контракты проверяют обязательные поля и типы, но допускают
новые поля ответа. `ranges`, `views`, `chrono`, `string_view`, scoped enum и
`source_location` используются для обхода данных, времени, API и диагностики.
Ресурсы libcurl освобождаются RAII-объектами; исключения не пересекают C callbacks.

Чтобы добавить ресурс, создайте клиент в `src/clients`, контракты его ответов,
тестовые данные и файл сценариев. Общий HTTP-клиент не меняется.
Чтобы добавить поле заказа, расширьте DTO и соответствующий контракт.
Все тесты создают собственные заказы; список проверяется по собственному ID,
без зависимости от общего количества и порядка записей.

## Покрытие и известные дефекты

- Цены всех размеров, количество, сумма смешанного заказа, зона доставки.
- Создание, `Location`, сохранение адреса и позиций, необязательная квартира.
- Некорректные payloads, структура ошибок, неизвестные и неверные UUID.
- Все **36 пар** шести статусов: разрешённые переходы, отказ и сохранение состояния.
- Отмена по статусам, повтор с той же причиной, запрет замены причины,
  длина причины, пробелы и кириллица / специальные символы в query string.
- Удаление по статусам, удаление отменённого заказа, отсутствие после удаления,
  повторное удаление, валидация параметров.
- Полный workflow, команды, события, policy, board, флаги этапов и связь с обычным API.

Проверено на GCC 16.2.1 и исходном приложении `a43ef6f`: **108 API-сценариев
и 8 unit-тестов проходят**, три проверки известных дефектов падают.

Три проверки `KnownDefects` включены в полный прогон и ожидают корректный HTTP-код:

| ID | Сценарий | Ожидается | В исходном приложении |
|---|---|---|---|
| BUG-001 | Сломанный JSON в `POST /orders` | `400` | `500` |
| BUG-002 | `{}` при смене статуса | `400` | `500` |
| BUG-003 | Доставка нового заказа через workflow | `409` | `500` |

Это локальные идентификаторы дефектов, не номера опубликованных GitHub Issues.
Тесты не отключаются и не считают `500` правильным ответом. После исправления
приложения их следует перенести в обычные группы и убрать метку `knownBug`.

## Allure

```bash
npm ci --ignore-scripts --no-audit --no-fund
npm run report
npm run report:open
```

Allure CLI **2.46.2** закреплён в `package-lock.json`. Результаты записываются
GoogleTest listener в официальном формате Allure.
Для каждого API-теста сохраняются имя, статус, время, параметры и шаги HTTP
с вложениями запроса / ответа. Падение контракта - `failed`, ошибка транспорта
во время теста - `broken`. Unit-тесты запускаются отдельно и в API-отчёт не входят.
Listener рассчитан на последовательное выполнение GoogleTest внутри процесса;
параллелизм возможен отдельными процессами с уникальными именами файлов.

При ручном запуске результаты накапливаются; перед новым независимым отчётом
удалите старый `allure-results/`. Автоматический скрипт делает это сам.
Вложения предназначены для локальных тестовых данных, а не для секретов.

Скриншот успешного прогона `TEST_PRESET=contract` (108 API-сценариев):

![Allure API report](docs/allure-report.png)

Чтобы обновить скриншот после прогона:

```bash
python3 -m http.server 18182 --bind 127.0.0.1 --directory allure-report

npx playwright install chromium
npm run report:screenshot

BROWSER_EXECUTABLE=/path/to/chrome npm run report:screenshot
```

`REPORT_URL` позволяет указать другой адрес отчёта. `allure-results/`,
`allure-report/`, `build/` и `node_modules/` не сохраняются в Git;
`docs/allure-report.png` сохраняется вместе с проектом.
