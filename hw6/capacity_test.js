import http from 'k6/http';
import { check } from 'k6';

const kBaseUrl = __ENV.BASE_URL || 'http://127.0.0.1:3333';
const kStageRates = (__ENV.STAGE_RATES || '10,20,40,240,320')
  .split(',')
  .map((rate) => Number(rate));
const kStageDurationSeconds = Number(__ENV.STAGE_DURATION || 25);

if (
  kStageRates.length < 4 ||
  kStageRates.length > 5 ||
  kStageRates.some((rate) => !Number.isInteger(rate) || rate <= 0) ||
  !Number.isInteger(kStageDurationSeconds) ||
  kStageDurationSeconds < 20 ||
  kStageDurationSeconds > 30
) {
  throw new Error('Use 4-5 positive STAGE_RATES and a STAGE_DURATION of 20-30 seconds');
}

export const options = {
  scenarios: Object.fromEntries(
    kStageRates.map((rate, stage_index) => [
      `stage_${stage_index + 1}`,
      {
        executor: 'constant-arrival-rate',
        exec: 'RunBusinessFlow',
        rate,
        timeUnit: '1s',
        duration: `${kStageDurationSeconds}s`,
        startTime: `${stage_index * kStageDurationSeconds}s`,
        preAllocatedVUs: Math.max(10, Math.ceil(rate / 2)),
        maxVUs: Math.max(20, rate * 2),
      },
    ])
  ),
  thresholds: {
    http_req_duration: ['p(95)<150', 'p(99)<300'],
    http_req_failed: ['rate<0.01'],
    checks: ['rate>0.99'],
  },
};

function ParseJson(response) {
  try {
    return response.json();
  } catch {
    return null;
  }
}

function RequestParams(endpoint, token) {
  const headers = { 'Content-Type': 'application/json' };

  if (token) {
    headers.Authorization = `Token ${token}`;
  }

  return { headers, tags: { endpoint } };
}

function RandomInteger(minimum, maximum) {
  return Math.floor(Math.random() * (maximum - minimum + 1)) + minimum;
}

function ReadQuotes() {
  const response = http.get(
    `${kBaseUrl}/api/quotes`,
    RequestParams('GET /api/quotes')
  );
  const body = ParseJson(response);

  check(response, {
    'quotes status is 200': (result) => result.status === 200,
    'quotes body is valid': () =>
      Array.isArray(body?.quotes) &&
      body.quotes.length > 0 &&
      body.quotes.every((quote) => typeof quote === 'string' && quote.length > 0),
  });
}

function ReadRatings(token) {
  const response = http.get(
    `${kBaseUrl}/api/ratings`,
    RequestParams('GET /api/ratings', token)
  );
  const body = ParseJson(response);

  check(response, {
    'ratings list status is 200': (result) => result.status === 200,
    'ratings list body is valid': () =>
      Array.isArray(body?.ratings) &&
      body.ratings.every(
        (rating) =>
          Number.isInteger(rating.id) &&
          Number.isInteger(rating.pizza_id) &&
          Number.isInteger(rating.stars)
      ),
  });
}

function GeneratePizza(token) {
  const request_body = {
    maxCaloriesPerSlice: RandomInteger(400, 1200),
    mustBeVegetarian: Math.random() < 0.5,
    minNumberOfToppings: 2,
    maxNumberOfToppings: RandomInteger(2, 6),
  };
  const response = http.post(
    `${kBaseUrl}/api/pizza`,
    JSON.stringify(request_body),
    RequestParams('POST /api/pizza', token)
  );
  const body = ParseJson(response);

  check(response, {
    'pizza status is 200': (result) => result.status === 200,
    'pizza body is valid': () =>
      Number.isInteger(body?.pizza?.id) &&
      body.pizza.id > 0 &&
      typeof body.pizza.name === 'string' &&
      Number.isFinite(body.calories) &&
      typeof body.vegetarian === 'boolean',
  });

  return body?.pizza?.id;
}

function RatePizza(token, pizza_id) {
  const stars = RandomInteger(1, 5);
  const response = http.post(
    `${kBaseUrl}/api/ratings`,
    JSON.stringify({ pizza_id, stars }),
    RequestParams('POST /api/ratings', token)
  );
  const body = ParseJson(response);

  check(response, {
    'rating status is 201': (result) => result.status === 201,
    'rating body matches request': () =>
      Number.isInteger(body?.id) &&
      body.id > 0 &&
      body.pizza_id === pizza_id &&
      body.stars === stars,
  });
}

export function setup() {
  const username = `hw4_${Date.now()}_${RandomInteger(1000, 9999)}`;
  const password = `k6_${RandomInteger(10000000, 99999999)}`;
  const credentials = { username, password };
  const registration = http.post(
    `${kBaseUrl}/api/users`,
    JSON.stringify(credentials),
    RequestParams('POST /api/users')
  );
  const registered_user = ParseJson(registration);
  const registration_valid = check(registration, {
    'registration status is 201': (result) => result.status === 201,
    'registration body is valid': () =>
      Number.isInteger(registered_user?.id) &&
      registered_user.id > 0 &&
      registered_user.username === username,
  });

  if (!registration_valid) {
    throw new Error(`Registration failed: ${registration.status} ${registration.body}`);
  }

  const login = http.post(
    `${kBaseUrl}/api/users/token/login`,
    JSON.stringify(credentials),
    RequestParams('POST /api/users/token/login')
  );
  const session = ParseJson(login);
  const login_valid = check(login, {
    'login status is 200': (result) => result.status === 200,
    'login returns token': () =>
      typeof session?.token === 'string' && session.token.length > 0,
  });

  if (!login_valid) {
    throw new Error(`Login failed: ${login.status} ${login.body}`);
  }

  return { token: session.token };
}

export function RunBusinessFlow(session) {
  const operation = Math.random();

  if (operation < 0.6) {
    ReadQuotes();
  } else if (operation < 0.8) {
    ReadRatings(session.token);
  } else {
    const pizza_id = GeneratePizza(session.token);

    if (Number.isInteger(pizza_id) && pizza_id > 0) {
      RatePizza(session.token, pizza_id);
    }
  }
}
