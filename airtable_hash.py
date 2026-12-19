
#!/usr/bin/env python3

import hashlib
import json
import re
import sys
from pathlib import Path

import requests


def read_config():
    """Extract Airtable configuration from politsake.h."""

    header = Path(__file__).resolve().parent / "politsake.h"

    if not header.is_file():
        sys.exit(f"Error: Cannot find {header}")

    content = header.read_text(encoding="utf-8")

    def extract(name):
        pattern = (
            rf'{re.escape(name)}\s*=\s*"([^"]+)"\s*;'
        )
        match = re.search(pattern, content)

        if not match:
            sys.exit(f"Error: {name} not found in politsake.h")

        return match.group(1)

    return (
        extract("prisonersListURL"),
        extract("airTableToken"),
    )


def fetch_all_records(url, token):
    """Fetch all Airtable records, including subsequent pages."""

    records = []
    offset = None

    while True:
        params = {"pageSize": 100}

        if offset:
            params["offset"] = offset

        response = requests.get(
            url,
            headers={"Authorization": f"Bearer {token}"},
            params=params,
            timeout=30,
        )

        #TODO: Add typing annotations
        if response.status_code != 200:
            return None

        response.raise_for_status()

        data = response.json()
        records.extend(data.get("records", []))

        offset = data.get("offset")

        if not offset:
            break

    return records


def calculate_hash(records):
    """Calculate deterministic SHA-256 of all returned records."""

    records.sort(key=lambda record: record["id"])

    canonical = json.dumps(
        records,
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=False,
    )

    return hashlib.sha256(canonical.encode("utf-8")).hexdigest()


def main():
    url, token = read_config()

    print("Reading Airtable configuration from politsake.h", file=sys.stderr)
    print("Fetching Airtable records...", file=sys.stderr)

    records = fetch_all_records(url, token)
    digest = calculate_hash(records)

    print(f"Records: {len(records)}", file=sys.stderr)
    print(f"{digest}")


if __name__ == "__main__":
    try:
        main()
    except requests.RequestException as exc:
        sys.exit(f"Airtable API error: {exc}")
