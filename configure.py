"""Crée la configuration privée directement dans le dossier du projet."""
from pathlib import Path
from getpass import getpass
import hashlib
import secrets
import re

def array(b):
    return '{' + ','.join(str(v) for v in b) + '}'

if __name__ == '__main__':
    target = Path(__file__).resolve().parent / 'include/local.h'
    phone = input('Mobile avec indicatif international (+...) : ').strip()
    if not re.fullmatch(r'\+[1-9][0-9]{7,14}', phone):
        raise SystemExit('Numéro incorrect. Entrer uniquement + et les chiffres.')
    pin = getpass('PIN personnel à six chiffres : ')
    if not re.fullmatch('[0-9]{6}', pin) or pin in ('123456','654321','246810') or len(set(pin))==1:
        raise SystemExit('Choisir six chiffres différents du code de démo et des suites simples.')
    if pin != getpass('Confirmer : '):
        raise SystemExit('Les codes diffèrent.')
    salt = secrets.token_bytes(16)
    key = hashlib.pbkdf2_hmac('sha256',pin.encode(),salt,20000)
    target.write_text(f'''#pragma once
constexpr char OWNER[]="{phone}";
constexpr unsigned char SALT[16]={array(salt)};
constexpr unsigned char HASH[32]={array(key)};
constexpr bool CONFIGURED=true;
''', encoding='ascii')
    print('Configuration écrite dans include/local.h. Ne pas publier ce fichier.')
