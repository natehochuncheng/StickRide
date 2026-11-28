"""Browser-level GPX import checks using a mocked device endpoint.

Install Playwright and Chromium, or set STICKRIDE_BROWSER to a Chromium executable.
"""

import os
from pathlib import Path
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1]
portal = (root / "include/Portal.h").read_text(encoding="utf-8-sig")
portal = portal.split('R"HTML(', 1)[1].rsplit(')HTML";', 1)[0]

with sync_playwright() as playwright:
    options = {"headless": True}
    if os.environ.get("STICKRIDE_BROWSER"):
        options["executable_path"] = os.environ["STICKRIDE_BROWSER"]
    browser = playwright.chromium.launch(**options)
    page = browser.new_page()
    uploads = []

    def respond(route):
        if route.request.url.endswith(("/route", "/map")):
            uploads.append(route.request.post_data)
            route.fulfill(status=200, body="saved")
        else:
            route.fulfill(status=200, content_type="text/html", body=portal)

    page.route("**/*", respond)
    page.goto("http://stickride.test/")
    page.locator("#file").set_input_files(str(root / "samples/sample.gpx"))
    page.locator("#send").click()
    page.get_by_text("saved", exact=True).wait_for()
    assert len(uploads[-1].splitlines()) == 6

    route_gpx = (
        b'<gpx xmlns="http://www.topografix.com/GPX/1/1"><rte>'
        b'<rtept lat="1" lon="2"/><rtept lat="3" lon="4"/></rte></gpx>'
    )
    page.locator("#file").set_input_files(
        {"name": "route.gpx", "mimeType": "application/gpx+xml", "buffer": route_gpx}
    )
    page.locator("#send").click()
    page.wait_for_function('document.querySelector("#status").textContent === "saved"')
    page.wait_for_timeout(200)
    assert len(uploads) == 2 and len(uploads[-1].splitlines()) == 2

    page.locator("#file").set_input_files(
        {"name": "bad.gpx", "mimeType": "application/gpx+xml", "buffer": b"<gpx><bad>"}
    )
    page.locator("#send").click()
    page.get_by_text("Invalid GPX XML.", exact=True).wait_for()
    assert len(uploads) == 2
    page.locator("#mapfile").set_input_files(
        {
            "name": "roads.srmap",
            "mimeType": "text/plain",
            "buffer": b"22694000,114211000,1,1\n22695000,114211000,1,0\n",
        }
    )
    page.locator("#mapbutton").click()
    page.locator("#mapstatus").get_by_text("saved", exact=True).wait_for()
    browser.close()
print("Portal tests passed: track, route, malformed XML, map selection")
