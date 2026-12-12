import os
import secrets
import string
import sys

FILE_SIZE = 4 * 1024 * 1024
ALPHABET = string.ascii_letters + string.digits

def create_files(directory, count):
    os.makedirs(directory, exist_ok=True)

    created = 0

    while created < count:
        length = secrets.randbelow(3) + 6
        name = ''.join(secrets.choice(ALPHABET) for _ in range(length))
        path = os.path.join(directory, name + ".bin")

        try:
            fd = os.open(
                path,
                os.O_CREAT | os.O_EXCL | os.O_WRONLY,
                0o644
            )

            try:
                os.posix_fallocate(fd, 0, FILE_SIZE)
            except:
                os.close(fd)
                os.unlink(path)
                raise

            os.close(fd)
            created += 1

        except FileExistsError:
            continue

    print(f"Created {created} files in {directory}")



if __name__ == "__main__":
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 10
    directory = "../data/StoragePool"

    create_files(directory, count)

    # print("Hello World")
    # print(count)