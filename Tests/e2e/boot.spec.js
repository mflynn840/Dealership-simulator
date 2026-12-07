const { test, expect } = require('@playwright/test');

test('demo boots and Unity canvas appears', async ({ page }) => {
  await page.goto('/', { waitUntil: 'domcontentloaded' });

  const canvas = page.locator('canvas');
  await expect(canvas.first(), 'Unity canvas should be present').toBeVisible({ timeout: 60_000 });

  // Give the WebGL build a moment to finish initializing its context.
  await page.waitForTimeout(5000);
  await expect(canvas.first()).toBeVisible();
});

test('page does not crash during boot', async ({ page }) => {
  const errors = [];
  page.on('pageerror', (err) => errors.push(String(err)));

  await page.goto('/', { waitUntil: 'domcontentloaded' });
  await expect(page.locator('canvas').first()).toBeVisible({ timeout: 60_000 });
  await page.waitForTimeout(5000);

  expect(errors, `Unexpected page errors: ${errors.join('; ')}`).toHaveLength(0);
});