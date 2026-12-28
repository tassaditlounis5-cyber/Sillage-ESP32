"""Publication facultative du journal exporté, en différé, via MQTT/TLS."""
from argparse import ArgumentParser
import csv
from datetime import datetime
from getpass import getpass
import json
import ssl

def messages(path):
    with open(path, encoding='utf-8-sig', newline='') as stream:
        rows = list(csv.DictReader(stream, delimiter=';'))
    if not 1 <= len(rows) <= 100:
        raise ValueError('Le journal doit contenir entre 1 et 100 événements.')
    for row in reversed(rows):
        stamp = datetime.fromisoformat(row['date_utc'].replace('Z', '+00:00'))
        if stamp.tzinfo is None:
            raise ValueError('Fuseau horaire absent')
        yield {'ts': int(stamp.timestamp()*1000), 'values': {
            'event': row['evenement'], 'mode': row['mode']}}

if __name__ == '__main__':
    cli = ArgumentParser(description=__doc__)
    cli.add_argument('csv')
    cli.add_argument('--host', help='Nom DNS du serveur MQTT compatible ThingsBoard')
    args = cli.parse_args()
    payload = json.dumps(list(messages(args.csv)),ensure_ascii=False)
    if not args.host:
        print(payload)
    else:
        import paho.mqtt.publish as publish
        token = getpass('Jeton de l’appareil : ')
        if not token:
            raise SystemExit('Jeton obligatoire.')
        publish.single('v1/devices/me/telemetry', payload=payload, qos=1,
                       hostname=args.host, port=8883, tls=ssl.create_default_context(),
                       auth={'username':token})
        print('Publication terminée.')
