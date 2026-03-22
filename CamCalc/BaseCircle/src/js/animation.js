
class CamAnimation {
    constructor(profileNum) {
        this.profileNum = profileNum;
        this.canvas = document.getElementById(`cam-canvas-${profileNum}`);
        this.ctx = this.canvas.getContext('2d');
        this.isPlaying = false;
        this.angle = 0;
        this.lastTime = 0;
        
        this.baseRadius = 0.75; // Inches (Default)
        this.lifterDia = 0.842; // Inches (LS default)
        this.crownDrop = 0.000;
        this.lobeType = 'intake';
        this.points = []; // [{lift, duration}]
        
        this.init();
    }

    init() {
        const btn = document.querySelector(`.play-pause[profile="${this.profileNum}"]`);
        btn.addEventListener('click', () => this.toggle());
    }

    toggle() {
        this.isPlaying = !this.isPlaying;
        const btn = document.querySelector(`.play-pause[profile="${this.profileNum}"]`);
        btn.textContent = this.isPlaying ? 'Pause Animation' : 'Play Animation';
        if (this.isPlaying) {
            this.lastTime = performance.now();
            requestAnimationFrame((t) => this.animate(t));
        }
    }

    updateData() {
        const inputs = document.getElementById(`input-${this.profileNum}`);
        if (!inputs) return;
        
        try {
            this.baseRadius = parseFloat(inputs.querySelector('.input_base_circle').value) / 2 || 0.75;
            this.lifterDia = parseFloat(inputs.querySelector('.input_lifter_dia').value) || 0.842;
            const crownDropInput = inputs.querySelector('.input_crown_drop');
            this.crownDrop = crownDropInput ? (parseFloat(crownDropInput.value) || 0) : 0;
            
            this.lobeType = inputs.querySelector('.input_lobe_type').value;
            
            const prefix = this.lobeType === 'intake' ? 'in_' : 'ex_';
            const lifts = [0.010, 0.020, 0.040, 0.050, 0.100, 0.150, 0.200, 0.250, 0.300, 0.350, 0.400, 0.450, 0.500];
            const peakInput = inputs.querySelector(this.lobeType === 'intake' ? '.input_lift_in' : '.input_lift_ex');
            let peakLift = parseFloat(peakInput.value) / 1000 || 0.5;
            
            const rawPoints = [{ lift: peakLift, duration: 0 }];
            lifts.forEach(L => {
                const input = inputs.querySelector(`.${prefix}${L.toFixed(3).substring(2)}`);
                if (input && input.value) {
                    const dur = parseFloat(input.value);
                    if (!isNaN(dur) && dur > 0) rawPoints.push({ lift: L, duration: dur });
                }
            });
            
            rawPoints.sort((a, b) => a.duration - b.duration);
            
            // Add anchor to 0 lift with 0 slope
            const last = rawPoints[rawPoints.length - 1];
            if (last.lift > 0) {
                rawPoints.push({ lift: 0, duration: last.duration + 30 });
            }
            rawPoints.push({ lift: 0, duration: 360 * 2 }); // Base circle extend
            
            this.points = rawPoints;
            this.prepareSpline();
        } catch (e) {
            console.error(e);
        }
    }

    prepareSpline() {
        // Monotonic Cubic Spline (Fritsch-Butland)
        const n = this.points.length;
        this.x = this.points.map(p => p.duration / 4);
        this.y = this.points.map(p => p.lift);
        this.m = new Array(n).fill(0);
        
        const secants = new Array(n - 1);
        for (let i = 0; i < n - 1; i++) {
            secants[i] = (this.y[i+1] - this.y[i]) / (this.x[i+1] - this.x[i]);
        }
        
        for (let i = 1; i < n - 1; i++) {
            this.m[i] = (secants[i-1] + secants[i]) / 2;
            if (secants[i-1] * secants[i] <= 0) this.m[i] = 0;
        }
        this.m[0] = 0; // Slope at peak lift MUST be 0 for a smooth nose
        this.m[n-1] = 0; // Slope at base circle is 0
    }

    getLiftAtAngle(deg) {
        const absDeg = Math.abs(deg);
        if (!this.x || absDeg > this.x[this.x.length - 1]) return 0;
        
        let i = 0;
        while (i < this.x.length - 1 && absDeg > this.x[i+1]) i++;
        if (i >= this.x.length - 1) return 0;
        
        const h = this.x[i+1] - this.x[i];
        const t = (absDeg - this.x[i]) / h;
        const t2 = t * t;
        const t3 = t2 * t;
        
        const h00 = 2*t3 - 3*t2 + 1;
        const h10 = t3 - 2*t2 + t;
        const h01 = -2*t3 + 3*t2;
        const h11 = t3 - t2;
        
        return h00 * this.y[i] + h10 * h * this.m[i] + h01 * this.y[i+1] + h11 * h * this.m[i+1];
    }
    
    getLiftDerivative(deg) {
        const absDeg = Math.abs(deg);
        if (!this.x || absDeg > this.x[this.x.length - 1]) return 0;
        
        let i = 0;
        while (i < this.x.length - 1 && absDeg > this.x[i+1]) i++;
        if (i >= this.x.length - 1) return 0;
        
        const h = this.x[i+1] - this.x[i];
        const t = (absDeg - this.x[i]) / h;
        const t2 = t * t;
        
        const h00p = 6*t2 - 6*t;
        const h10p = 3*t2 - 4*t + 1;
        const h01p = -6*t2 + 6*t;
        const h11p = 3*t2 - 2*t;
        
        const dpdt = h00p * this.y[i] + h10p * h * this.m[i] + h01p * this.y[i+1] + h11p * h * this.m[i+1];
        const deriv = (dpdt / h) / (Math.PI / 180); // L' in units per radian
        return deg < 0 ? -deriv : deriv;
    }

    animate(time) {
        if (!this.isPlaying) return;
        
        const dt = time - this.lastTime;
        this.lastTime = time;
        
        this.angle += dt * 0.025; // Half speed for realism
        if (this.angle >= 360) this.angle -= 360;
        
        this.updateData();
        try {
            this.draw();
        } catch (e) {
            console.error(`Draw error in profile ${this.profileNum}:`, e);
            this.isPlaying = false;
        }
        
        if (this.isPlaying) {
            requestAnimationFrame((t) => this.animate(t));
        }
    }

    draw() {
        const ctx = this.ctx;
        const w = this.canvas.width;
        const h = this.canvas.height;
        const cx = w / 2;
        const cy = h / 2 + 60;
        const scale = 160; 
        
        ctx.clearRect(0, 0, w, h);
        
        if (this.points.length < 3) {
            ctx.fillStyle = "#666";
            ctx.textAlign = "center";
            ctx.font = "14px Arial";
            ctx.fillText("Enter peak lift and 3+ duration points", cx, cy - 60);
            return;
        }

        const lifterR = (this.lifterDia / 2) * scale;
        
        // --- Calculate Crown Radius (Rc) ---
        // Formula: Rc = (r^2 + h^2) / (2h) where r is lifter radius and h is crown drop
        let Rc_inches = Infinity; 
        if (this.crownDrop > 0) {
            const r_in = this.lifterDia / 2;
            Rc_inches = (r_in * r_in + this.crownDrop * this.crownDrop) / (2 * this.crownDrop);
        }
        const Rc = Rc_inches * scale; // in pixels

        // --- Calculate Lifter Height and Contact Point ---
        let maxLobeY = -999;
        let contactX = 0;
        let maxContactOffset_in = 0; // For tracking min required dia
        
        const A = this.angle * Math.PI / 180;
        const cosA = Math.cos(A);
        const sinA = Math.sin(A);

        // Scan the exact drawn cam geometry to perfectly match the visual shape
        for (let i = 0; i < 360; i += 1) {
            const theta = (i <= 180 ? i : i - 360);
            const lift = this.getLiftAtAngle(theta);
            const rad = theta * Math.PI / 180;
            const Rb = this.baseRadius;
            let Lprime = this.getLiftDerivative(theta); 
            
            // Adjust maximum contact distance calculation based on Crown
            let actualContactOffset_in = Math.abs(Lprime);
            if (Rc_inches !== Infinity) {
                // For a spherical follower, the contact point offset is smaller
                // approx: L' * (Rc / (Rc + Rb + L))
                actualContactOffset_in = Math.abs(Lprime) * (Rc_inches / (Rc_inches + Rb + lift));
            }
            if (actualContactOffset_in > maxContactOffset_in) {
                maxContactOffset_in = actualContactOffset_in;
            }
            
            // Safety: Clamp Lprime to slightly more than lifter radius to prevent geom spikes
            const maxLprime = (this.lifterDia / 2) * 1.1; 
            if (Lprime > maxLprime) Lprime = maxLprime;
            if (Lprime < -maxLprime) Lprime = -maxLprime;
            
            // Prevent undercut swallowtail (inversion) at the nose
            const radFromNose = Math.abs(rad);
            if (radFromNose < Math.PI / 2) {
                const maxLprimeUndercut = (Rb + lift) * Math.tan(radFromNose);
                if (Lprime < -maxLprimeUndercut) Lprime = -maxLprimeUndercut;
                if (Lprime > maxLprimeUndercut) Lprime = maxLprimeUndercut;
            }
            
            // Point on the cam surface in cam frame
            const camX = ((Rb + lift) * Math.sin(rad) + Lprime * Math.cos(rad)) * scale;
            const camY = -((Rb + lift) * Math.cos(rad) - Lprime * Math.sin(rad)) * scale;

            // Rotate to global frame
            const x_g = camX * cosA - camY * sinA;
            const y_g = camX * sinA + camY * cosA;
            
            const upY = -y_g; // distance upward from cam center
            
            if (Math.abs(x_g) <= lifterR) {
                // If the lifter is crowned, it curves UPWARD at the edges.
                // We subtract the crown drop at this horizontal position.
                let localDrop = 0;
                if (Rc !== Infinity) {
                    // Circle equation: y = Rc - sqrt(Rc^2 - x^2)
                    localDrop = Rc - Math.sqrt(Rc * Rc - x_g * x_g);
                    if (isNaN(localDrop)) localDrop = 0; 
                }
                
                const effectivePushY = upY - localDrop;
                
                if (effectivePushY > maxLobeY) {
                    maxLobeY = effectivePushY;
                    contactX = x_g;
                }
            }
        }
        
        const lifterBottomY = cy - maxLobeY;
        const lifterWidth = this.lifterDia * scale;
        const lifterHeight = 200;

        // Draw Cam
        ctx.save();
        ctx.translate(cx, cy);
        ctx.rotate(this.angle * Math.PI / 180);
        
        // Cam Shape calculation for Flat Tappet (Envelope)
        ctx.beginPath();
        for (let i = 0; i < 360; i += 1) {
            const theta = (i <= 180 ? i : i - 360);
            const lift = this.getLiftAtAngle(theta);
            
            // For a flat tappet, the contact point on the cam corresponds to the lift derivative
            const rad = theta * Math.PI / 180;
            const L = lift; 
            const Rb = this.baseRadius;
            let Lprime = this.getLiftDerivative(theta); 
            
            // Safety: Clamp Lprime to slightly more than lifter radius to prevent geom spikes
            const maxLprime = (this.lifterDia / 2) * 1.1; 
            if (Lprime > maxLprime) Lprime = maxLprime;
            if (Lprime < -maxLprime) Lprime = -maxLprime;

            // Prevent undercut swallowtail (inversion) at the nose
            const radFromNose = Math.abs(rad);
            if (radFromNose < Math.PI / 2) {
                const maxLprimeUndercut = (Rb + L) * Math.tan(radFromNose);
                if (Lprime < -maxLprimeUndercut) Lprime = -maxLprimeUndercut;
                if (Lprime > maxLprimeUndercut) Lprime = maxLprimeUndercut;
            }
            
            // Point on the cam surface in cam frame
            const camX = ((Rb + L) * Math.sin(rad) + Lprime * Math.cos(rad)) * scale;
            const camY = -((Rb + L) * Math.cos(rad) - Lprime * Math.sin(rad)) * scale;
            
            if (i === 0) ctx.moveTo(camX, camY);
            else ctx.lineTo(camX, camY);
        }
        ctx.closePath();
        
        const grad = ctx.createRadialGradient(0, 0, 10, 0, 0, 150);
        grad.addColorStop(0, '#eee');
        grad.addColorStop(0.3, '#ccc');
        grad.addColorStop(1, '#888');
        ctx.fillStyle = grad;
        ctx.fill();
        ctx.strokeStyle = '#444';
        ctx.lineWidth = 2;
        ctx.stroke();
        
        ctx.beginPath();
        ctx.arc(0, 0, 25, 0, Math.PI * 2);
        const shaftGrad = ctx.createRadialGradient(0, 0, 5, 0, 0, 25);
        shaftGrad.addColorStop(0, '#555');
        shaftGrad.addColorStop(1, '#222');
        ctx.fillStyle = shaftGrad;
        ctx.fill();
        ctx.stroke();
        ctx.restore();
        
        // Draw Lifter
        const lifterGrad = ctx.createLinearGradient(cx - lifterWidth/2, 0, cx + lifterWidth/2, 0);
        lifterGrad.addColorStop(0, '#aaa');
        lifterGrad.addColorStop(0.5, '#eee');
        lifterGrad.addColorStop(1, '#888');
        ctx.fillStyle = lifterGrad;
        
        // Draw crowned bottom if applicable
        ctx.beginPath();
        ctx.moveTo(cx - lifterWidth/2, lifterBottomY - lifterHeight);
        ctx.lineTo(cx + lifterWidth/2, lifterBottomY - lifterHeight);
        
        if (Rc === Infinity) {
            ctx.lineTo(cx + lifterWidth/2, lifterBottomY);
            ctx.lineTo(cx - lifterWidth/2, lifterBottomY);
        } else {
            // Draw arc for crown
            ctx.lineTo(cx + lifterWidth/2, lifterBottomY - (Rc - Math.sqrt(Rc*Rc - (lifterWidth/2)*(lifterWidth/2))));
            
            // Draw spherical face
            for (let x = lifterWidth/2; x >= -lifterWidth/2; x -= 2) {
                const drop = Rc - Math.sqrt(Rc*Rc - x*x);
                ctx.lineTo(cx + x, lifterBottomY - drop);
            }
            
            ctx.lineTo(cx - lifterWidth/2, lifterBottomY - (Rc - Math.sqrt(Rc*Rc - (lifterWidth/2)*(lifterWidth/2))));
        }
        
        ctx.closePath();
        ctx.fill();
        ctx.strokeStyle = '#333';
        ctx.stroke();
        
        // Contact point glow
        let actualContactY = lifterBottomY;
        if (Rc !== Infinity) {
            actualContactY = lifterBottomY - (Rc - Math.sqrt(Rc*Rc - contactX*contactX));
        }
        
        ctx.beginPath();
        ctx.arc(cx + contactX, actualContactY, 5, 0, Math.PI * 2);
        ctx.fillStyle = 'red';
        ctx.fill();
        ctx.shadowBlur = 10;
        ctx.shadowColor = 'red';
        ctx.lineWidth = 1;
        ctx.stroke();
        ctx.shadowBlur = 0;

        // Bottom edge indicator (for reference)
        ctx.beginPath();
        ctx.moveTo(cx - lifterWidth/2, lifterBottomY);
        ctx.lineTo(cx + lifterWidth/2, lifterBottomY);
        ctx.strokeStyle = 'rgba(255, 0, 0, 0.1)';
        ctx.lineWidth = 1;
        ctx.stroke();
        
        // Live Lift Readout
        const currentLift = (maxLobeY / scale) - this.baseRadius;
        const displayLift = Math.max(0, currentLift).toFixed(3);
        ctx.fillStyle = "#333";
        ctx.font = "bold 16px Arial";
        ctx.textAlign = "left";
        ctx.fillText(`Lift: ${displayLift}"`, 10, 30);
        
        // Minimum Required Lifter Diameter Readout
        // Multiply by 2 because contact offset is radius from center
        const minReqDia = (maxContactOffset_in * 2).toFixed(3);
        ctx.font = "14px Arial";
        ctx.fillText(`Min Req Dia: ${minReqDia}"`, 10, 50);
    }
}

function initAnimations() {
    console.log("Initializing Cam Animations...");
    const animations = [];
    for (let i = 1; i <= 4; i++) {
        const canv = document.getElementById(`cam-canvas-${i}`);
        if (canv) {
            animations.push(new CamAnimation(i));
        } else {
            console.warn(`Canvas cam-canvas-${i} not found`);
        }
    }
}

if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', initAnimations);
} else {
    initAnimations();
}
