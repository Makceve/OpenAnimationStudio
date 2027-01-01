import unittest
from animate import plan,validate
class PlanTests(unittest.TestCase):
 def test_order(self):
  p=plan('blue robot walks, then jumps, then waves in a garden')
  self.assertEqual([s['action'] for s in p['shots']],['walk','jump','wave'])
  self.assertEqual(p['character'],'blue');self.assertEqual(p['environment'],'garden');validate(p)
 def test_uzbek(self):
  p=plan('Қизил робот қорда рақсга тушади ва сакрайди')
  self.assertEqual(p['character'],'red');self.assertEqual(p['environment'],'winter');validate(p)
 def test_russian(self):
  self.assertEqual(plan('робот танцует на пляже')['environment'],'beach')
 def test_reject(self):
  with self.assertRaises(ValueError):plan('unrecognized')
 def test_duration(self):
  p=plan('jump then wave',seconds=3,fps=12,width=480,height=270)
  self.assertEqual(p['shots'][-1]['end'],36)
 def test_invalid_shot(self):
  p=plan('wave');p['shots'][0]['start']=2
  with self.assertRaises(AssertionError):validate(p)
if __name__=='__main__':unittest.main()
