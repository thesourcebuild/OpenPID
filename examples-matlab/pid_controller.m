classdef pid_controller < handle
    % pid_controller - MATLAB port of src/open_pid.c/open_pid.h.
    %
    % A handle class (reference semantics), matching the C API's pattern of
    % mutating a PID_struct_t through a pointer: pid.update(...) mutates
    % this object in place, same as pid_update(&pid, ...) does in C.
    %
    % Mode:            0 = manual,        1 = automatic
    % Direction:       1 = direct,       -1 = reverse
    % Proportional-on: 0 = on error,      1 = on measurement, 2 = weighted

    properties
        Kp
        Ki
        Kd
        tau = 0
        out_min
        out_max
        rate_limit = 0
        sample_time
        direction = 1
        mode = 0
        p_on = 0
        setpoint_weight = 1
    end

    properties (Access = private)
        integrator = 0
        differentiator = 0
        prev_measurement = 0
        prev_output = 0
        primed = false
    end

    methods
        function obj = pid_controller(Kp, Ki, Kd, sample_time, out_min, out_max)
            obj.Kp = max(Kp, 0);
            obj.Ki = max(Ki, 0);
            obj.Kd = max(Kd, 0);

            if sample_time > 0
                obj.sample_time = sample_time;
            else
                obj.sample_time = 1;
            end

            if out_min < out_max
                obj.out_min = out_min;
                obj.out_max = out_max;
            else
                obj.out_min = 0;
                obj.out_max = 255;
            end

            obj.reset();
        end

        function set_tunings(obj, Kp, Ki, Kd)
            if Kp < 0 || Ki < 0 || Kd < 0
                return
            end
            obj.Kp = Kp;
            obj.Ki = Ki;
            obj.Kd = Kd;
        end

        function set_derivative_filter(obj, tau)
            if tau < 0
                return
            end
            obj.tau = tau;
        end

        function set_sample_time(obj, sample_time)
            if sample_time <= 0
                return
            end
            obj.sample_time = sample_time;
        end

        function set_output_limits(obj, out_min, out_max)
            if out_min >= out_max
                return
            end
            obj.out_min = out_min;
            obj.out_max = out_max;
            obj.integrator = min(max(obj.integrator, out_min), out_max);
            obj.prev_output = min(max(obj.prev_output, out_min), out_max);
        end

        function set_rate_limit(obj, rate_limit)
            if rate_limit > 0
                obj.rate_limit = rate_limit;
            else
                obj.rate_limit = 0;
            end
        end

        function set_direction(obj, direction)
            obj.direction = direction;
        end

        function set_proportional_mode(obj, p_on)
            if p_on == 0
                obj.p_on = 0;
                obj.setpoint_weight = 1;
            elseif p_on == 1
                obj.p_on = 1;
                obj.setpoint_weight = 0;
            elseif p_on == 2
                obj.p_on = 2;
                if obj.setpoint_weight <= 0 || obj.setpoint_weight >= 1
                    obj.setpoint_weight = 0.5;
                end
            end
        end

        function set_setpoint_weight(obj, weight)
            if weight < 0 || weight > 1
                return
            end

            obj.setpoint_weight = weight;
            if weight == 0
                obj.p_on = 1;
            elseif weight == 1
                obj.p_on = 0;
            else
                obj.p_on = 2;
            end
        end

        function set_mode(obj, mode, bumpless_output)
            if mode == 1 && obj.mode == 0
                obj.integrator = min(max(bumpless_output, obj.out_min), obj.out_max);
                obj.prev_output = obj.integrator;
                obj.differentiator = 0;
                obj.primed = false; % reseed prev_measurement on the next update()
            end
            obj.mode = mode;
        end

        function reset(obj)
            obj.integrator = 0;
            obj.differentiator = 0;
            obj.prev_measurement = 0;
            obj.prev_output = min(max(0, obj.out_min), obj.out_max);
            obj.primed = false;
        end

        function output = update(obj, setpoint, measurement)
            if obj.mode == 0
                obj.prev_measurement = measurement;
                output = obj.prev_output;
                return
            end

            dt = obj.sample_time;
            dir = obj.direction;
            err = setpoint - measurement;
            d_measurement = measurement - obj.prev_measurement;

            % Proportional-on-error (default): a direct term added to the
            % output. Proportional-on-measurement instead folds
            % -Kp*dMeasurement into the integrator, which smooths the
            % response to setpoint changes.
            p_on_error_weight = obj.setpoint_weight;
            p_on_measurement_weight = 1 - obj.setpoint_weight;
            proportional = dir * obj.Kp * p_on_error_weight * err;

            % Integral, with simple anti-windup via clamping to the output range
            obj.integrator = obj.integrator + dir * obj.Ki * dt * err;
            if p_on_measurement_weight > 0 && obj.primed
                obj.integrator = obj.integrator - dir * obj.Kp * p_on_measurement_weight * d_measurement;
            end
            obj.integrator = min(max(obj.integrator, obj.out_min), obj.out_max);

            % Derivative on measurement (no kick on setpoint changes),
            % optionally low-pass filtered (bilinear-transform
            % discretization). Skipped on the first sample after
            % Init/reset/auto-transfer since prev_measurement isn't yet
            % meaningful.
            if ~obj.primed
                obj.differentiator = 0;
            elseif obj.tau > 0
                obj.differentiator = (2*dir*obj.Kd*(-d_measurement) + (2*obj.tau - dt)*obj.differentiator) ...
                                      / (2*obj.tau + dt);
            else
                obj.differentiator = -dir * obj.Kd * d_measurement / dt;
            end

            out = proportional + obj.integrator + obj.differentiator;
            out = min(max(out, obj.out_min), obj.out_max);

            if obj.rate_limit > 0 && obj.primed
                max_step = obj.rate_limit * dt;
                delta = out - obj.prev_output;
                if delta > max_step
                    out = obj.prev_output + max_step;
                elseif delta < -max_step
                    out = obj.prev_output - max_step;
                end
            end

            obj.prev_output = out;
            obj.prev_measurement = measurement;
            obj.primed = true;
            output = out;
        end
    end
end
