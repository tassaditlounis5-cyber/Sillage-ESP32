from pathlib import Path
import os
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.getenv('CHROME_BIN'),args=['--disable-gpu'])
    page = browser.new_page(viewport={'width':1360,'height':980})
    page.on('pageerror',lambda error: print(error))
    page.goto((Path(__file__).resolve().parents[1]/'interface/index.html').as_uri())
    page.set_default_timeout(3000)
    if os.getenv('PREVIEW'):
        page.screenshot(path=os.getenv('PREVIEW'),full_page=True)
    def enter(digits):
        for d in digits:
            page.keyboard.press(d)
        page.click('#action')
    page.click('#action')
    enter('246810')
    code = page.inner_text('#message').split()[-1]
    enter(code)
    assert page.inner_text('#led')=='Verte'
    with page.expect_download() as export:
        page.click('#export')
    csv = export.value.path().read_text(encoding="utf-8-sig")
    assert '246810' not in csv and code not in csv and ';DEMO' in csv
    from importlib.util import spec_from_file_location, module_from_spec
    spec=spec_from_file_location('publish', Path(__file__).resolve().parents[1]/'tools/publish.py')
    mod=module_from_spec(spec)
    spec.loader.exec_module(mod)
    assert list(mod.messages(export.value.path()))[-1]['values']['mode']=='DEMO'
    page.click('#action')
    for i in range(3):
        page.click('#action')
        enter('111111')
    assert page.is_disabled('#action')
    page.click('#reset')
    page.set_viewport_size({'width':375,'height':810})
    assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
    page.click('#action')
    enter('246810')
    page.evaluate('deadline=performance.now()-1;expire()')
    assert page.inner_text('#fails')=='1 / 3'
    page.evaluate('hardware=true;serialLine("S|PIN|30|1|READY|-")')
    assert page.inner_text('#prompt')=='Code personnel'
    page.evaluate('serialLine("S|OTP|90|1|READY|-")')
    assert page.is_hidden('#message')
    page.evaluate('serialLine("S|GRANTED|12|0|READY|-")')
    assert page.inner_text('#led')=='Verte'
    page.evaluate('last=performance.now()-4000;expire()')
    assert page.inner_text('#led')=='Inconnu'
    browser.close()
    print("OK - interface, codes, verrouillage, expiration, largeur mobile, trames USB simulées")
