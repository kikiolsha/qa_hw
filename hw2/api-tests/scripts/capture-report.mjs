import { chromium } from 'playwright';
import { mkdir } from 'node:fs/promises';

const browser = await chromium.launch({
  executablePath: process.env.BROWSER_EXECUTABLE || undefined,
});
try {
  const page = await browser.newPage({ viewport: { width: 1440, height: 1080 } });
  await page.goto(process.env.REPORT_URL || 'http://127.0.0.1:18182', {
    waitUntil: 'networkidle',
  });
  await page.getByText('Overview', { exact: true }).first().waitFor();
  await page.locator('.widget').first().waitFor();
  await mkdir('docs', { recursive: true });
  await page.screenshot({ path: 'docs/allure-report.png', fullPage: true });
  console.log('Saved docs/allure-report.png');
} finally {
  await browser.close();
}
