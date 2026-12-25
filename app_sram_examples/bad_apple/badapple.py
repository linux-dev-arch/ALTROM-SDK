
import cv2
import numpy as np
import struct
import sys
import os
import argparse
import time


MAGIC = b"BAPL"
VERSION = 1
HEADER_SIZE = 16


def get_settings():
    parser = argparse.ArgumentParser(
        description="Bad Apple video converter for ALTROM.",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter
    )

    parser.add_argument("input", nargs="?", help="Input video file")
    parser.add_argument("output", nargs="?", help="Output .bin file")

    parser.add_argument("--width", type=int, default=240,
                        help="Output video width")
    parser.add_argument("--height", type=int, default=128,
                        help="Output video height")
    parser.add_argument("--fps", type=int, default=24,
                        help="Output playback FPS")
    parser.add_argument("--threshold", type=int, default=128,
                        help="Black/white threshold (0-255)")

    args = parser.parse_args()

    if not args.input:
        args.input = input("Input video file: ").strip().strip('"')

    if not args.output:
        args.output = input("Output file [BADAPPLE.BIN]: ").strip().strip('"')
        if not args.output:
            args.output = "BADAPPLE.BIN"

    if args.width <= 0 or args.height <= 0:
        parser.error("Width and height must be positive.")

    if args.width % 8 != 0:
        parser.error("Width must be divisible by 8 (1-bit format).")

    if args.fps <= 0:
        parser.error("FPS must be positive.")

    if not 0 <= args.threshold <= 255:
        parser.error("Threshold must be between 0 and 255.")

    return args


def convert(args):
    if not os.path.isfile(args.input):
        raise FileNotFoundError(
            f"Input video not found: {args.input}"
        )

    cap = cv2.VideoCapture(args.input)

    if not cap.isOpened():
        raise RuntimeError("Could not open input video.")

    source_fps = cap.get(cv2.CAP_PROP_FPS)
    source_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))

    if source_fps <= 0 or source_frames <= 0:
        cap.release()
        raise RuntimeError("Invalid video metadata.")

    duration = source_frames / source_fps
    expected_frames = int(duration * args.fps)

    row_bytes = args.width // 8
    frame_size = row_bytes * args.height
    estimated_size = HEADER_SIZE + expected_frames * frame_size

    print("\n========== BAD APPLE CONVERTER ==========")
    print(f"Input:          {args.input}")
    print(f"Output:         {args.output}")
    print(f"Source FPS:     {source_fps:.2f}")
    print(f"Output FPS:     {args.fps}")
    print(f"Resolution:     {args.width}x{args.height}")
    print(f"Threshold:      {args.threshold}")
    print(f"Duration:       {duration:.2f} seconds")
    print(f"Expected frames:{expected_frames:>8}")
    print(f"Frame size:     {frame_size:,} bytes")
    print(f"Estimated size: {estimated_size / 1024 / 1024:.2f} MiB")
    print("=========================================\n")

    confirm = input("Start conversion? [Y/n]: ").strip().lower()

    if confirm == "n":
        cap.release()
        print("Cancelled.")
        return

    frame_index = 0
    output_count = 0
    next_source_frame = 0.0
    step = source_fps / args.fps

    start_time = time.time()

    try:
        with open(args.output, "wb") as out:

            # Write placeholder header.
            out.write(struct.pack(
                "<4sHHHHI",
                MAGIC,
                VERSION,
                args.width,
                args.height,
                args.fps,
                0
            ))

            while True:
                ok, frame = cap.read()

                if not ok:
                    break

                if frame_index >= next_source_frame:

                    gray = cv2.cvtColor(
                        frame,
                        cv2.COLOR_BGR2GRAY
                    )

                    h, w = gray.shape

                    # Preserve aspect ratio.
                    scale = min(
                        args.width / w,
                        args.height / h
                    )

                    new_w = max(1, int(w * scale))
                    new_h = max(1, int(h * scale))

                    resized = cv2.resize(
                        gray,
                        (new_w, new_h),
                        interpolation=cv2.INTER_AREA
                    )

                    # Center image on black background.
                    canvas = np.zeros(
                        (args.height, args.width),
                        dtype=np.uint8
                    )

                    x = (args.width - new_w) // 2
                    y = (args.height - new_h) // 2

                    canvas[
                        y:y + new_h,
                        x:x + new_w
                    ] = resized

                    # Convert to 1-bit monochrome.
                    binary = canvas >= args.threshold

                    # Pack 8 pixels per byte, MSB first.
                    packed = np.packbits(
                        binary.reshape(-1),
                        bitorder="big"
                    )

                    out.write(packed.tobytes())

                    output_count += 1
                    next_source_frame += step

                    # Progress display.
                    if output_count % 10 == 0:
                        percent = min(
                            100,
                            frame_index / source_frames * 100
                        )

                        elapsed = time.time() - start_time

                        print(
                            f"\rProgress: {percent:6.2f}% | "
                            f"Frames: {output_count}/{expected_frames} | "
                            f"Elapsed: {elapsed:.1f}s",
                            end="",
                            flush=True
                        )

                frame_index += 1

            # Update frame count in header.
            out.seek(12)
            out.write(struct.pack("<I", output_count))

    finally:
        cap.release()

    elapsed = time.time() - start_time
    actual_size = os.path.getsize(args.output)

    print("\n\n============== COMPLETE ==============")
    print(f"Frames converted: {output_count}")
    print(f"Resolution:      {args.width}x{args.height}")
    print(f"Playback FPS:    {args.fps}")
    print(f"Frame size:      {frame_size:,} bytes")
    print(f"Output size:     {actual_size / 1024 / 1024:.2f} MiB")
    print(f"Time taken:      {elapsed:.2f} seconds")
    print(f"Output file:     {args.output}")
    print("=======================================")


if __name__ == "__main__":
    try:
        settings = get_settings()
        convert(settings)

    except KeyboardInterrupt:
        print("\nConversion interrupted.")

    except Exception as e:
        print(f"\nERROR: {e}")
        sys.exit(1)
