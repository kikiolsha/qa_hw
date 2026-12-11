import http from 'k6/http';
import { check } from 'k6';

const kBaseUrl = __ENV.BASE_URL || 'http://127.0.0.1:3333';

export default function SmokeTest() {
  const response = http.get(`${kBaseUrl}/api/quotes`, {
    tags: { endpoint: 'GET /api/quotes' },
  });

  let body;

  try {
    body = response.json();
  } catch {
    body = null;
  }

  check(response, {
    'quotes status is 200': (result) => result.status === 200,
    'quotes contains nonempty strings': () =>
      Array.isArray(body?.quotes) &&
      body.quotes.length > 0 &&
      body.quotes.every((quote) => typeof quote === 'string' && quote.length > 0),
  });
}
