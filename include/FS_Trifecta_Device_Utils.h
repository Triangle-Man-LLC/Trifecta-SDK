/// Driver for the Trifecta series of IMU/AHRS/INS devices
/// Copyright 2026 4rge.ai and/or Triangle Man LLC
/// Usage and redistribution of this code is permitted
/// but this notice must be retained in all copies of the code.

/// THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
/// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE,
/// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
/// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#ifndef TRIFECTA_DEVICE_UTILS_H
#define TRIFECTA_DEVICE_UTILS_H

#include "FS_Trifecta_Defs.h"
#include "FS_Trifecta_Interfaces.h"

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

#define FS_CIRCULAR_BUFFER_SIZE FS_MAX_DATA_LENGTH // == 512

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        FS_SCANNER_IDLE,
        FS_SCANNER_COMMAND,
        FS_SCANNER_PACKET
    } fs_scanner_state_t;

    int fs_segment_commands(fs_device_info_t *device_handle, const void *cmd_buf, size_t buf_len);
    int fs_base64_encode(const void *data, size_t len, char *output_buffer, size_t buffer_size);
    int fs_base64_decode(const char *input, void *output_buffer, size_t buffer_size, size_t *decoded_length);
    int obtain_packet_length(int packet_type);
    int segment_packets(fs_device_info_t *device_handle, const void *rx_buf, size_t rx_len);
    int base64_to_packet(fs_device_info_t *device_handle, char *segment, size_t length);

    static inline void fs_cb_push(fs_bytes_ringbuffer_t *rb, const uint8_t *data, size_t len)
    {
        for (size_t i = 0; i < len; i++)
        {
            rb->buffer[rb->head] = data[i];
            rb->head = (rb->head + 1) % FS_MAX_DATA_LENGTH;

            if (rb->count < FS_MAX_DATA_LENGTH)
            {
                rb->count++;
            }
            else
            {
                rb->tail = (rb->tail + 1) % FS_MAX_DATA_LENGTH;
            }
        }
    }

    static inline size_t fs_cb_peek(fs_bytes_ringbuffer_t *rb, uint8_t *out_buf, size_t max_len)
    {
        size_t to_copy = (rb->count < max_len) ? rb->count : max_len;

        for (size_t i = 0; i < to_copy; i++)
        {
            size_t index = (rb->tail + i) % FS_MAX_DATA_LENGTH;
            out_buf[i] = rb->buffer[index];
        }

        return to_copy;
    }
    
    static inline size_t fs_cb_pop(fs_bytes_ringbuffer_t *rb, uint8_t *out_buf, size_t len)
    {
        size_t to_pop = (rb->count < len) ? rb->count : len;

        for (size_t i = 0; i < to_pop; i++)
        {
            size_t index = rb->tail;
            if (out_buf)
                out_buf[i] = rb->buffer[index];

            rb->tail = (rb->tail + 1) % FS_MAX_DATA_LENGTH;
            rb->count--;
        }

        return to_pop;
    }

    typedef struct
    {
        int colon_index;
        int binary_index;
        int exclam_index;
        int semicolon_index;
    } fs_delimiter_indices_t;

    fs_delimiter_indices_t fs_scan_delimiters(const uint8_t *buffer, size_t len);

    /// @brief Resolve the payload extent of one framed packet from scanned delimiters.
    ///
    /// Prefers the binary framing ('@') over base64 (':') when both are present.
    /// Both framings place the payload between the header and the '!'.
    ///
    /// @param indices   Delimiter positions from fs_scan_delimiters()
    /// @param out_start Receives the offset of the first payload byte
    /// @param out_len   Receives the payload length in bytes
    /// @return 0 on success, -1 if the delimiters do not describe a packet
    int fs_framed_packet_span(const fs_delimiter_indices_t *indices,
                              size_t *out_start,
                              size_t *out_len);

#ifdef __cplusplus
}
#endif

#endif