def parse_status_line(line: str) -> dict:
    if not line.startswith("STATUS "):
        raise ValueError(f"Expected STATUS line, got: {line}")

    fields = {}
    for token in line[len("STATUS ") :].split():
        if "=" not in token:
            continue
        key, value = token.split("=", 1)
        fields[key] = value
    return fields
