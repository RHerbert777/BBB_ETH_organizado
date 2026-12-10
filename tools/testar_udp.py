#!/usr/bin/env python3
"""Teste UDP echo sem dependencias externas; execute no computador."""
import argparse
import socket
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ip", default="192.168.1.2")
    parser.add_argument("--porta", type=int, default=49152)
    parser.add_argument("--timeout", type=float, default=3.0)
    args = parser.parse_args()
    payloads = [b"A", b"Ola BBB Ethernet", bytes(range(64)), bytes(range(256)) * 2]
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.settimeout(args.timeout)
            sock.connect((args.ip, args.porta))
            for payload in payloads:
                sock.send(payload)
                reply = sock.recv(2048)
                if reply != payload:
                    print(f"FALHOU: resposta diferente para {len(payload)} bytes.")
                    return 1
                print(f"OK: {len(payload)} bytes enviados e devolvidos exatamente.")
    except (OSError, OverflowError) as error:
        print(f"FALHOU: {error}. Confira ping, IP, porta e log serial.", file=sys.stderr)
        return 1
    print("UDP echo validado nos quatro tamanhos.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
