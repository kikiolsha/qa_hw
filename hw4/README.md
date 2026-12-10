# нагрузочное тестирование QuickPizza

проект содержит smoke-тест, пятиступенчатый capacity-тест, [HTML-отчет](capacity_report.html) и [инженерный отчет](REPORT.md). для повторного запуска нужны docker и linux с поддержкой `--network host`

из каталога `hw4` запустите локальный QuickPizza с лимитами из задания:

```sh
docker run --rm -d --name hw4-quickpizza -p 127.0.0.1:3333:3333 --cpus=0.5 --memory=512m ghcr.io/grafana/quickpizza-local@sha256:43c33138705e78ec26a0f057e0e6144663ddb7a82a66bb7a0083245965a70244
```

проверьте доступность API:

```sh
curl --noproxy '*' http://127.0.0.1:3333/api/quotes
```

запустите smoke-тест на 5 VU в течение 15 секунд:

```sh
docker run --rm --network host -v "$PWD":/work:ro -w /work grafana/k6@sha256:3d8e5c7f1d53ec59408c2ffbd9943602a0985ffcbd4a2430ec00f3ffca89796e run --vus 5 --duration 15s smoke.js
```

во втором терминале можно наблюдать CPU и RAM сервиса:

```sh
docker stats hw4-quickpizza
```

запустите основной тест с выгрузкой HTML-отчета:

```sh
docker run --rm --network host -u "$(id -u):$(id -g)" -v "$PWD":/work -w /work -e K6_WEB_DASHBOARD=true -e K6_WEB_DASHBOARD_EXPORT=/work/capacity_report.html grafana/k6@sha256:3d8e5c7f1d53ec59408c2ffbd9943602a0985ffcbd4a2430ec00f3ffca89796e run capacity_test.js
```

в `capacity_test.js` по умолчанию заданы 5 ступеней по 25 секунд с целями 10, 20, 40, 240 и 320 итераций/с. их можно изменить переменными окружения `STAGE_RATES` и `STAGE_DURATION`, передав их в контейнер через `-e`; допустимы 4-5 положительных значений и 20-30 секунд на ступень. адрес сервиса меняется через `BASE_URL`. на двух перегруженных ступенях пороги SLO нарушаются намеренно, поэтому основной прогон может завершиться кодом `99`

после проверки остановите сервис:

```sh
docker stop hw4-quickpizza
```
