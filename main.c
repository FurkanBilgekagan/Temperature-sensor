#include <stdio.h>
#include <math.h>     // Required for log()
#include <libpynq.h>  // PYNQ Library

/**
 * Converts calculated resistance to temperature using the B-parameter equation.
 * Calibrated specifically for the PYNQ-Z2 ADC electrical characteristics.
 */
double r_to_t(double r_t) {
    if (r_t <= 0) return -999.0;

    /* * CALIBRATION LOGIC:
     * We map the "observed" resistance to our actual room temperature.
     * Based on our logs, the PYNQ calculates ~20200 Ohms at room temperature.
     */
    double actual_room_temp_c = 24.3;              // Current room temperature in Celsius
    double t_0 = 273.15 + actual_room_temp_c;      // Convert to Kelvin
    double r_0 = 20200.0;                          // Resistance observed by PYNQ at t_0
    double beta = 3950.0;                          // Standard Beta for my home kit NTC

    // Steinhart-Hart B-parameter equation
    double temp_kelvin = 1.0 / (1.0 / t_0 + (1.0 / beta) * log(r_t / r_0));
    
    return temp_kelvin - 273.15; // Convert back to Celsius
}

int main(void) {
    // DIAGNOSTIC START: Initializing hardware components
    printf("\n[STEP 1] Initializing PYNQ... ");
    fflush(stdout);
    pynq_init();
    printf("DONE!\n");

    printf("[STEP 2] Initializing ADC... ");
    fflush(stdout);
    adc_init();
    printf("DONE!\n");

    printf("[STEP 3] Initializing Buttons... ");
    fflush(stdout);
    buttons_init();
    printf("DONE!\n");

    printf("\n--- System is running! (Press BUTTON0 to stop) ---\n");
    fflush(stdout);

    double v_out, v_ref, r_t, temperature;
    
    // R2: Our fixed resistor measured with myDAQ, 10 kohm resistor can't be used due to limitations of adc on pynq board < 1 V.
    double R2 = 3880.0; 

    while(!get_button_state(BUTTON0)) {
        v_out = adc_read_channel(ADC0); 
        v_ref = adc_read_channel(ADC1); 

        // If wires are out, v_out will be close to 0 or floating noise
        if (v_out > 0.01) {
            // Standard voltage divider formula to derive resistance
            r_t = (v_ref - v_out) * R2 / v_out; 
            temperature = r_to_t(r_t); 
            
            printf("Temp: %.2f C | V_out: %.3f V | R_ntc (Observed): %.1f Ohm\n", 
                    temperature, v_out, r_t);
        } else {
            // This triggers when the analog pin is disconnected
            printf("STATUS -> No input detected (Wires unplugged). V_out: %.4f V\n", v_out);
        }

        fflush(stdout); // Force text to appear in terminal immediately
        sleep_msec(1000); 
    }

    // Safe shutdown
    adc_destroy();
    buttons_destroy();
    pynq_destroy();
    printf("\nProgram closed safely.\n");
    return 0;
}
