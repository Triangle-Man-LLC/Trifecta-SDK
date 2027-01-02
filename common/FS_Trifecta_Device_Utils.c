/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#include "FS_Trifecta_Defs.h"
#include "FS_Trifecta_Device_Utils.h"
#include "FS_Trifecta_Saver.h"

// Base64 character set
static const char base64_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

//
static char current_decode_buffer[FS_MAX_PACKET_LENGTH] = {0};

/// @brief Internal function to enqueue a command into the command queue...
/// @param str Command string
/// @param len Command length
/// @return 0 if successful
static int fs_enqueue_into_command_queue(fs_device_info_t *device_handle, const fs_command_info_t *cmd)
{
    if (!FS_RINGBUFFER_PUSH(&device_handle->command_queue, FS_MAX_CMD_QUEUE_LENGTH, cmd))
    {
        fs_log_output("[Trifecta-Device-Utils] Device command queue was full!");
        return -1;
    }
    return 0;
}

/// @brief Parse all commands from a received string - used for TCP and serial command handlers
/// @param cmd_buf The buffer containing all commands
/// @param buf_len The length of the received buffer
/// @returns Error code (if any)
int fs_segment_commands(fs_device_info_t *device_handle, const void *cmd_buf, size_t buf_len)
{
    fs_command_info_t cmd = {0};
    unsigned int input_pos = 0;

    enum
    {
        WAITING,
        READING
    } state = WAITING;

    const char *input = (const char *)cmd_buf;

    for (size_t i = 0; i < buf_len; i++)
    {
        char inByte = input[i];

        if (inByte == CMD_TERMINATOR)
        {
            cmd.payload[input_pos] = '\0';
            if (fs_enqueue_into_command_queue(device_handle, &cmd) != 0)
            {
                fs_log_output("[Trifecta-Device-Utils] Error with device command segment/enqueue!");
                return -1;
            }
            input_pos = 0;
            memset(cmd.payload, 0, sizeof(cmd.payload));
            state = WAITING;
        }
        else if (inByte == '\n' || inByte == '\r' || inByte == '\0')
        {
            if (state == WAITING)
            {
                input_pos = 0;
                memset(cmd.payload, 0, sizeof(cmd.payload));
            }
            else
            {
                cmd.payload[input_pos] = '\0';
                input_pos = 0;
                memset(cmd.payload, 0, sizeof(cmd.payload));
                return 3; // Unexpected terminator mid-command
            }
        }
        else
        {
            state = READING;
            if (input_pos < (FS_MAX_CMD_LENGTH - 1))
            {
                cmd.payload[input_pos++] = inByte;
            }
            else
            {
                input_pos = 0; // Truncate and discard overflowed commands
                memset(cmd.payload, 0, sizeof(cmd.payload));
            }
        }
    }
    return 0;
}

static const int8_t base64_lookup[256] = {
    -1, -1, -1, -1, -1, -1, -1, -1, // 0–7
    -1, -1, -1, -1, -1, -1, -1, -1, // 8–15
    -1, -1, -1, -1, -1, -1, -1, -1, // 16–23
    -1, -1, -1, -1, -1, -1, -1, -1, // 24–31
    -1, -1, -1, -1, -1, -1, -1, -1, // 32–39
    -1, -1, -1, 62, -1, -1, -1, 63, // 40–47 ('+'=62, '/'=63)
    52, 53, 54, 55, 56, 57, 58, 59, // 48–55 ('0'–'7')
    60, 61, -1, -1, -1, -1, -1, -1, // 56–63 ('8','9')
    -1, 0, 1, 2, 3, 4, 5, 6,        // 64–71 ('A'–'G')
    7, 8, 9, 10, 11, 12, 13, 14,    // 72–79 ('H'–'O')
    15, 16, 17, 18, 19, 20, 21, 22, // 80–87 ('P'–'W')
    23, 24, 25, -1, -1, -1, -1, -1, // 88–95 ('X','Y','Z')
    -1, 26, 27, 28, 29, 30, 31, 32, // 96–103 ('a'–'g')
    33, 34, 35, 36, 37, 38, 39, 40, // 104–111 ('h'–'o')
    41, 42, 43, 44, 45, 46, 47, 48, // 112–119 ('p'–'w')
    49, 50, 51, -1, -1, -1, -1, -1, // 120–127 ('x','y','z')
    -1, -1, -1, -1, -1, -1, -1, -1, // 128–135
    -1, -1, -1, -1, -1, -1, -1, -1, // 136–143
    -1, -1, -1, -1, -1, -1, -1, -1, // 144–151
    -1, -1, -1, -1, -1, -1, -1, -1, // 152–159
    -1, -1, -1, -1, -1, -1, -1, -1, // 160–167
    -1, -1, -1, -1, -1, -1, -1, -1, // 168–175
    -1, -1, -1, -1, -1, -1, -1, -1, // 176–183
    -1, -1, -1, -1, -1, -1, -1, -1, // 184–191
    -1, -1, -1, -1, -1, -1, -1, -1, // 192–199
    -1, -1, -1, -1, -1, -1, -1, -1, // 200–207
    -1, -1, -1, -1, -1, -1, -1, -1, // 208–215
    -1, -1, -1, -1, -1, -1, -1, -1, // 216–223
    -1, -1, -1, -1, -1, -1, -1, -1, // 224–231
    -1, -1, -1, -1, -1, -1, -1, -1, // 232–239
    -1, -1, -1, -1, -1, -1, -1, -1, // 240–247
    -1, -1, -1, -1, -1, -1, -1, -1  // 248–255
};

// Helper function to map Base64 characters to values
static inline int base64_char_to_value(char c)
{
    return base64_lookup[(uint8_t)c];
}

// Base64 encode function
int fs_base64_encode(const void *data, size_t len, char *output_buffer, size_t buffer_size)
{
    const unsigned char *input = (const unsigned char *)data;
    size_t i, j;

    if (buffer_size < 4 * ((len + 2) / 3) + 1)
    {
        // Buffer size is too small
        fprintf(stderr, "Buffer size is too small for Base64 encoding.\n");
        return -1;
    }

    for (i = 0, j = 0; i < len;)
    {
        uint32_t octet_a = i < len ? input[i++] : 0;
        uint32_t octet_b = i < len ? input[i++] : 0;
        uint32_t octet_c = i < len ? input[i++] : 0;

        uint32_t triple = (octet_a << 0x10) + (octet_b << 0x08) + octet_c;

        output_buffer[j++] = base64_chars[(triple >> 3 * 6) & 0x3F];
        output_buffer[j++] = base64_chars[(triple >> 2 * 6) & 0x3F];
        output_buffer[j++] = base64_chars[(triple >> 1 * 6) & 0x3F];
        output_buffer[j++] = base64_chars[(triple >> 0 * 6) & 0x3F];
    }

    // Add padding characters if needed
    for (i = 0; i < (4 * ((len + 2) / 3) - j); i++)
    {
        output_buffer[j++] = '=';
    }

    output_buffer[j] = '\0'; // Null terminator
    return 0;
}

int fs_base64_decode(const char *input, void *output_buffer, size_t buffer_size, size_t *decoded_length)
{
    unsigned char *output = (unsigned char *)output_buffer;
    size_t input_length = fs_safe_strnlen(input, FS_MAX_DATA_LENGTH);
    size_t i, j;
    int padding = 0;

    // Calculate padding
    if (input_length >= 1 && input[input_length - 1] == '=')
        padding++;
    if (input_length >= 2 && input[input_length - 2] == '=')
        padding++;

    if (buffer_size < 3 * (input_length / 4) - padding)
    {
        // Buffer size is too small
        fs_log_output("[Trifecta-Device-Utils] Base64 decode failed: Buffer size %d is too small for Base64 decoding. Required: %d", buffer_size, 3 * (input_length / 4) - padding);
        return -1;
    }

    *decoded_length = 0;
    for (i = 0, j = 0; i < input_length;)
    {
        uint32_t sextet_a = input[i] == '=' ? 0 : base64_char_to_value(input[i++]);
        uint32_t sextet_b = input[i] == '=' ? 0 : base64_char_to_value(input[i++]);
        uint32_t sextet_c = input[i] == '=' ? 0 : base64_char_to_value(input[i++]);
        uint32_t sextet_d = input[i] == '=' ? 0 : base64_char_to_value(input[i++]);

        if (sextet_a == -1 || sextet_b == -1 || sextet_c == -1 || sextet_d == -1)
        {
            // Invalid Base64 character detected
            // fprintf(stderr, "Invalid Base64 character detected at index %u: 0x%X\n", i, input[i - 1]);
            // fprintf(stderr, "String in question (len %d): %s\n", input_length, input);
            // if(input[i-1] == 0x0)
            // {
            //     continue; // Ignore the space which appears for some reason...
            // }
            fs_log_output("[Trifecta-Device-Utils] Base64 decode failed: Invalid Base64 character detected at index %u: 0x%X\n", i, input[i - 1]);
            return -1;
        }

        uint32_t triple = (sextet_a << 3 * 6) + (sextet_b << 2 * 6) + (sextet_c << 1 * 6) + (sextet_d << 0 * 6);

        if (j < buffer_size)
            output[j++] = (triple >> 2 * 8) & 0xFF;
        if (j < buffer_size)
            output[j++] = (triple >> 1 * 8) & 0xFF;
        if (j < buffer_size)
            output[j++] = (triple >> 0 * 8) & 0xFF;

        *decoded_length += 3;
    }

    // Correct length for padding '=' characters
    *decoded_length -= padding;
    return 0;
}

/// @brief Computes a CRC16 from the given data.
/// @param data
/// @param length
/// @return CRC16
static uint16_t compute_crc16(const uint8_t *data, size_t length)
{
    uint16_t crc = 0xFFFF;
    for (uint8_t i = 0; i < length; i++)
    {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t b = 0; b < 8; b++)
        {
            if (crc & 0x8000)
            {
                crc = (crc << 1) ^ 0x1021;
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}

/// @brief Validates the CRC16 of the given frame.
/// @param frame
/// @param total_length
/// @return
static bool validate_crc16(const uint8_t *frame, size_t total_length)
{
    if (total_length < 4)
    {
        return false;
        // too small to contain LEN + CRC
    }
    uint8_t payload_len = frame[1];
    uint8_t expected_total = 1 + 1 + payload_len + 2;
    if (expected_total != total_length)
    {
        return false; // malformed frame
    }
    uint16_t received_crc = (uint16_t)frame[total_length - 2] | ((uint16_t)frame[total_length - 1] << 8);
    uint16_t computed_crc = compute_crc16(&frame[2], payload_len);
    return (received_crc == computed_crc);
}

/// @brief
/// @param packet_type The packet type indication
/// @return
int obtain_packet_length(int packet_type)
{
    size_t packet_length = 0;
    switch (packet_type)
    {
    case C_PACKET_TYPE_IMU:
    case C_PACKET_TYPE_AHRS:
    case C_PACKET_TYPE_INS:
    case C_PACKET_TYPE_RESERVED:
        packet_length = sizeof(fs_imu_composite_packet_t);
        break;
    case S_PACKET_TYPE_IMU:
    case S_PACKET_TYPE_AHRS:
    case S_PACKET_TYPE_INS:
    case S_PACKET_TYPE_RESERVED:
        packet_length = sizeof(fs_imu_regular_packet_t);
        break;
    case C2_PACKET_TYPE_IMU:
    case C2_PACKET_TYPE_AHRS:
    case C2_PACKET_TYPE_INS:
    case C2_PACKET_TYPE_RESERVED:
        packet_length = sizeof(fs_imu_composite_packet_2_t);
        break;
    case C64_PACKET_TYPE_IMU:
    case C64_PACKET_TYPE_AHRS:
    case C64_PACKET_TYPE_INS:
    case C64_PACKET_TYPE_RESERVED:
        packet_length = sizeof(fs_imu_composite_packet_64_t);
        break;
    case S64_PACKET_TYPE_IMU:
    case S64_PACKET_TYPE_AHRS:
    case S64_PACKET_TYPE_INS:
    case S64_PACKET_TYPE_RESERVED:
        packet_length = sizeof(fs_imu_regular_packet_64_t);
        break;
    case C642_PACKET_TYPE_IMU:
    case C642_PACKET_TYPE_AHRS:
    case C642_PACKET_TYPE_INS:
    case C642_PACKET_TYPE_RESERVED:
        packet_length = sizeof(fs_imu_composite_packet_64_2_t);
        break;
    default:
        return 0;
    }

    return packet_length;
}

/// @brief Internal function to enqueue a packet into the packet queue...
/// @param str Command string
/// @param len Command length
/// @return 0 if successful
int fs_enqueue_into_packet_queue(fs_device_info_t *device_handle, const fs_packet_union_t *packet)
{
    if (!FS_RINGBUFFER_PUSH_FORCE(&device_handle->packet_buf_queue, FS_MAX_PACKET_QUEUE_LENGTH, packet))
    {
        fs_log_output("[Trifecta-Device-Utils] Warning: Device packet queue was full! Packet dropped.");
        return -1;
    }

    // Update the last received packet...
    memcpy(&device_handle->last_received_packet, packet, sizeof(device_handle->last_received_packet));

    if (device_handle->save_context) // If file saving is enabled, this passes the packet to the save context as well.
    {
        fs_save_on_packet(device_handle->save_context,
                          device_handle,
                          &device_handle->last_received_packet);
    }

    return 0;
}

/// @brief Parse the packet buffer and attempt to separate out the packets
/// @param rx_buf
/// @param rx_len
/// @return
int segment_packets(fs_device_info_t *device_handle,
                    const void *rx_buf,
                    size_t rx_len)
{
    if (!rx_buf || rx_len == 0 || rx_len > FS_MAX_DATA_LENGTH)
    {
        fs_log_output("[Trifecta-Device-Utils] Invalid RX buffer");
        return -1;
    }

    const uint8_t *buf = (const uint8_t *)rx_buf;
    size_t pos = 0;
    int packet_count = 0;

    while (pos < rx_len)
    {
        /* 1. Read packet type safely */
        uint8_t packet_type = buf[pos];

        /* 2. Lookup expected packet length */
        size_t packet_length = obtain_packet_length(packet_type);

        if (packet_length == 0)
        {
            /* Unknown byte (corruption, or the stream position desynced):
             * skip it and rescan for the next header instead of discarding
             * the whole buffer. Bailing out here used to poison the caller's
             * byte stream permanently - one bad byte killed the stream for
             * good, which looked exactly like the device disconnecting. */
            fs_log_output("[Trifecta-Device-Utils] Skipping unknown byte 0x%02X at pos %zu (resync)",
                          packet_type, pos);
            pos += 1;
            continue;
        }

        /* 3. Check for partial packet at end of buffer */
        if (pos + packet_length > rx_len)
        {
            /* Truncated tail: keep everything already enqueued and report it;
             * the caller's framing/circular buffer delivers the remaining
             * bytes on a subsequent chunk. */
            fs_log_output("[Trifecta-Device-Utils] Partial packet detected: need more bytes");
            return (int)packet_count;
        }

        /* 4. Copy into aligned local struct */
        fs_packet_union_t pkt;
        memcpy(&pkt, buf + pos, packet_length);

        if (pkt.composite.type != packet_type)
        {
            /* Desync indicator: skip one byte and rescan rather than
             * dropping the rest of the buffer. */
            fs_log_output("[Trifecta-Device-Utils] Packet type mismatch: header=%u struct=%u (resync)",
                          packet_type, pkt.composite.type);
            pos += 1;
            continue;
        }

        if (packet_type >= C64_PACKET_TYPE_IMU && packet_type <= C64_PACKET_TYPE_RESERVED)
        {
            uint64_t t = pkt.composite64.time;
            fs_log_output("[Trifecta-Device-Utils] Packet type %u, len=%zu, timestamp=%" PRIu64,
                          packet_type, packet_length, t);
        }
        else if (packet_type >= C642_PACKET_TYPE_IMU && packet_type <= C642_PACKET_TYPE_RESERVED)
        {
            uint64_t t = pkt.composite64_2.time;
            fs_log_output("[Trifecta-Device-Utils] Packet type %u, len=%zu, timestamp=%" PRIu64,
                          packet_type, packet_length, t);
        }
        else
        {
            uint32_t t = pkt.composite.time;
            fs_log_output("[Trifecta-Device-Utils] Packet type %u, len=%zu, timestamp=%u",
                          packet_type, packet_length, t);
        }

        fs_enqueue_into_packet_queue(device_handle, &pkt);

        packet_count++;
        pos += packet_length;
    }

    return packet_count;
}

/// @brief Parse a Base64 string into the appropriate packet structure
/// @param segment The Base64 encoded string segment
/// @param length The length of the Base64 encoded string segment
/// @return Status code
int base64_to_packet(fs_device_info_t *device_handle, char *segment, size_t length)
{
    // Check for null pointer
    if (segment == NULL)
    {
        fs_log_output("[Trifecta-Device-Utils] Base64 decode failed: Segment was NULL!");
        return -1;
    }

    size_t decoded_size = 0;
    segment[length] = 0;

    if (fs_base64_decode(segment, &current_decode_buffer, sizeof(current_decode_buffer), &decoded_size) != 0)
    {
        fs_log_output("[Trifecta-Device-Utils] Base64 decode failed!");
        return -1;
    }

    int packet_length = obtain_packet_length(((fs_imu_composite_packet_t *)current_decode_buffer)->type);
    if (packet_length <= 0)
    {
        fs_log_output("[Trifecta-Device-Utils] Rejected invalid packet type: %d!",
                      ((fs_imu_composite_packet_t *)current_decode_buffer)->type);
        return -1;
    }

    if (fs_enqueue_into_packet_queue(device_handle, (fs_packet_union_t *)current_decode_buffer) != 0)
    {
        fs_log_output("[Trifecta-Device-Utils] Error: Could not place packet into packet queue!");
        return -1;
    }

    fs_log_output("[Trifecta-Device-Utils] Scanned packet (B64)! Timestamp: %lu - Type: %d",
                  ((fs_imu_composite_packet_t *)current_decode_buffer)->time,
                  ((fs_imu_composite_packet_t *)current_decode_buffer)->type);
    return 0;
}

/// @brief Scan a buffer for delimiter positions.
/// @param buffer Pointer to the byte buffer
/// @param len Length of the buffer
/// @return Struct containing first index of each delimiter, or -1 if not found
fs_delimiter_indices_t fs_scan_delimiters(const uint8_t *buffer, size_t len)
{
    fs_delimiter_indices_t result = {-1, -1, -1, -1}; // Add binary_index
    int b64_candidate = -1;
    int bin_candidate = -1;

    for (size_t i = 0; i < len; i++)
    {
        if (buffer[i] == PACKET_HEADER)
        {
            /* First header only, and only while no footer has been seen yet:
             * a later ':' opens the NEXT frame in the buffer, and keeping it
             * would pair this frame's footer with the wrong header. */
            if (b64_candidate == -1 && result.exclam_index == -1)
                b64_candidate = (int)i;
        }
        else if (buffer[i] == PACKET_HEADER_V2)
        {
            if (bin_candidate == -1 && result.exclam_index == -1)
                bin_candidate = (int)i;
        }
        else if (buffer[i] == PACKET_FOOTER)
        {
            if (result.exclam_index == -1)
                result.exclam_index = (int)i;

            if (result.colon_index == -1 && b64_candidate != -1)
                result.colon_index = b64_candidate;

            if (result.binary_index == -1 && bin_candidate != -1)
                result.binary_index = bin_candidate;
        }
        else if (buffer[i] == CMD_TERMINATOR && result.semicolon_index == -1)
        {
            result.semicolon_index = (int)i;
        }

        if (result.colon_index != -1 &&
            result.binary_index != -1 &&
            result.exclam_index != -1 &&
            result.semicolon_index != -1)
            break;
    }

    return result;
}
