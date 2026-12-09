# UI Testing Playground - C++23 Web tests

автотесты трех задач [UI Testing Playground](http://www.uitestingplayground.com/home):
Sample App, Dynamic Table и AJAX Data. браузер управляется через W3C WebDriver;
тесты написаны на C++23 с GoogleTest. JavaScript в проекте используется только
для снимка готового Allure-отчета

## Требования

- GCC 14+ или совместимый компилятор с `std::expected`, его монадическими методами и
  `std::format`; CMake 3.25+, Ninja, libcurl 7.85+ с development-заголовками
- Docker с Compose v2, curl, Bash
- Node.js 20+, npm и Java 17+ для Allure CLI

CMake использует установленные GoogleTest 1.14+ и nlohmann/json 3.12+ либо
скачивает закрепленные версии 1.17.0 и 3.12.0. Для первой загрузки зависимостей,
Docker-образа и npm-пакетов нужен доступ к сети, в Docker'е запускается
`selenium/standalone-chrome:4.54.0-20261124` с готовыми Chrome и ChromeDriver

## Быстрый запуск

из папки проекта:

```bash
bash scripts/run-tests.sh
```

скрипт собирает C++-тесты, поднимает изолированный браузер на порту 4444,
ждет готовности WebDriver, выполняет тесты и создает `allure-report/`.
После завершения контейнер удаляется. При падениях отчет тоже генерируется

порт можно изменить через `WEBDRIVER_PORT=4445`. сайт задается через `SITE_URL`.
по умолчанию используется HTTP-адрес из задания. Chrome перенаправляет его на
HTTPS. скрипт разрешает текущий сертификат этой площадки только для ее адреса,
для других сайтов проверка сертификата включена

## Ручной запуск

```bash
cmake --preset debug
cmake --build --preset debug --parallel 3
docker compose -f compose.yml up -d
until curl --noproxy '*' --fail --silent http://127.0.0.1:4444/status |
  grep -Eq '"ready"[[:space:]]*:[[:space:]]*true'; do sleep 1; done
export ALLURE_RESULTS_DIR="$PWD/allure-results"
export ACCEPT_INSECURE_CERTS=true
ctest --preset all
docker compose -f compose.yml down

npm ci --ignore-scripts --no-audit --no-fund
npm run report
npm run report:open
```

если WebDriver уже запущен отдельно, используйте `WEBDRIVER_URL` и запускайте
`ctest --preset all` без Docker Compose. каждый тест открывает отдельную сессию;
тесты выполняются последовательно. проверить список сценариев без браузера можно
командой `./build/debug/web_tests --gtest_list_tests`.
`ctest` показывает один запуск `web_scenarios`; внутри него выполняются пять
отдельных GoogleTest-сценариев

| Переменная | Значение по умолчанию | Назначение |
|---|---|---|
| `SITE_URL` | `http://www.uitestingplayground.com` | Адрес тестируемого сайта |
| `WEBDRIVER_URL` | `http://127.0.0.1:4444` | Адрес Selenium / ChromeDriver |
| `WEBDRIVER_PORT` | `4444` | Порт контейнера для автоматического запуска |
| `WAIT_TIMEOUT_MS` | `25000` | Ожидание AJAX-результата |
| `POLL_INTERVAL_MS` | `200` | Период проверки условия |
| `HEADLESS` | `true` | Запуск браузера без окна |
| `ACCEPT_INSECURE_CERTS` | `false` | Разрешить сертификат площадки в тестовой сессии |
| `ALLURE_RESULTS_DIR` | `allure-results` | Каталог результатов Allure |
| `BUILD_JOBS` | `3` | Параллелизм сборки в скрипте |

## Проверки

- Sample App: успешный вход с `pwd`, выход, неверный пароль и пустое имя,
  поля ищутся по `name`, поскольку страница генерирует новые `id` при открытии
- Dynamic Table: значение CPU строки Chrome сравнивается с желтой меткой после
  трех загрузок страницы, строка и столбец находятся по заголовкам, без привязки
  к позиции.
- AJAX Data: кнопка запускает запрос, тест ждет появления видимой метки,
  проверяет ее текст и нажимает на нее, синхронизация использует условие и
  таймаут, а не задержку фиксированной длины

## Архитектура

```text
src/config/ чтение и проверка конфигурации
src/core/ Result<T> = std::expected<T, Error>
src/webdriver/ HTTP-адаптер W3C WebDriver, RAII-сессия, ожидания
src/pages/ Page Object для трех задач и компонент таблицы
src/reporting/ GoogleTest listener, Allure JSON и вложения
tests/support/ браузерная фикстура и диагностика при ошибке
tests/*_test.cpp сценарии и утверждения
```

`BrowserSession` служит адаптером протокола WebDriver, классы страниц реализуют
Page Object, а `TableComponent` выделяет переиспользуемую часть страницы,
фикстура создает новую RAII-сессию на тест и закрывает ее даже после ошибки.
страница не знает об HTTP и JSON.
при падении в Allure прикладываются PNG-скриншот и HTML страницы, в отчете
сохраняются сценарии, статус, шаги и параметры

## Allure

скриншот успешного прогона: 5 из 5 сценариев пройдены.

![Allure Web tests](docs/allure-report.png)

чтобы обновить скриншот после `npm run report`, запустите сервер для каталога
`allure-report/` и в другом терминале снимите страницу:

```bash
python3 -m http.server 18183 --bind 127.0.0.1 --directory allure-report
npx playwright install chromium
npm run report:screenshot
```

`REPORT_URL` и `BROWSER_EXECUTABLE` позволяют указать другой адрес отчета и
установленный браузер. `build/`, `allure-results/`, `allure-report/` и `node_modules/`
исключены из Git; `docs/allure-report.png` сохраняется вместе с кодом.
