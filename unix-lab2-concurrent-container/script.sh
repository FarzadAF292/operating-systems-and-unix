
#!/bin/sh
set -eu

DIR="/shared"

container_id=$(cat /proc/sys/kernel/random/uuid)
counter=0

mkdir -p "$DIR"

exec 9>>"$DIR/.lock"

while :; do
    flock -x 9

    number=1
    while :; do
        filename=$(printf '%03d' "$number")
        file="$DIR/$filename"

        if [ ! -e "$file" ]; then
            break
        fi

        number=$((number + 1))
    done

    counter=$((counter + 1))
    printf '%s %s\n' "$container_id" "$counter" > "$file"

    flock -u 9

    printf 'Created %s | ID: %s | Count: %s\n' \
        "$filename" "$container_id" "$counter"

    sleep 1
    
    flock -x 9
    rm -f "$file"
    flock -u 9

    printf 'Deleted %s\n' "$filename"

    sleep 1
done